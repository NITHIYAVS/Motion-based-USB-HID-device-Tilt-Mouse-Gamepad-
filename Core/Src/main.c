/**
 ******************************************************************************
 * @file    main.c
 * @brief   STM32F407 USB HID Tilt Mouse — Main Application
 *
 * @details Application entry point implementing a state machine that:
 *          1. Initializes SPI1, GPIO, USB OTG FS peripherals
 *          2. Verifies LIS3DSHTR accelerometer via WHO_AM_I + self-test
 *          3. Reads accelerometer at 400Hz
 *          4. Passes data through signal processing pipeline
 *          5. Sends USB HID mouse reports at 100Hz
 *          6. Uses LEDs to indicate system status
 *          7. Reads user button (PA0) as left-click
 *
 *          State Machine:
 *          ┌──────┐    ┌────────┐    ┌────────┐
 *          │ INIT │───▶│USB_WAIT│───▶│  IDLE  │◀──┐
 *          └──────┘    └────────┘    └────────┘   │
 *              │                          │        │
 *              │ (self-test fail)         │        │
 *              ▼                          ▼        │
 *          ┌──────┐                   ┌────────┐   │
 *          │ERROR │                   │ ACTIVE │───┘
 *          └──────┘                   └────────┘
 *
 * @author  Your Name
 * @date    2024
 ******************************************************************************
 */

#include "main.h"
#include "usbd_core.h"
#include "usbd_desc.h"
#include "usbd_hid.h"
#include <string.h>

/* ============================================================================
 * PRIVATE VARIABLES
 * ============================================================================ */

/* HAL peripheral handles */
SPI_HandleTypeDef    hspi1;
USBD_HandleTypeDef   hUsbDeviceFS;

/* Application layer objects */
static LIS3DSH_Config_t  accel_config;
static FilterState_t     filter_state;
static App_State_t       app_state = APP_STATE_INIT;

/* Timing */
static uint32_t last_report_tick  = 0;
static uint32_t last_btn_tick     = 0;

/* Button state tracking */
static bool btn_was_pressed        = false;

/* ============================================================================
 * PRIVATE FUNCTION DECLARATIONS
 * ============================================================================ */

static void     App_Init(void);
static void     App_RunStateMachine(void);
static void     App_StateInit(void);
static void     App_StateIdle(void);
static void     App_StateActive(void);
static void     App_StateError(void);
static void     App_StateUsbWait(void);
static bool     App_IsButtonPressed(void);
static void     App_UpdateLEDs(void);

/* ============================================================================
 * MAIN ENTRY POINT
 * ============================================================================ */

int main(void)
{
    /* Step 1: Initialize HAL library and system clock */
    HAL_Init();
    SystemClock_Config();   /* Configure 168 MHz from HSE + PLL             */

    /* Step 2: Initialize all configured peripherals */
    App_Init();

    /* Step 3: Run the application state machine forever */
    while (1)
    {
        App_RunStateMachine();
    }
}

/* ============================================================================
 * PERIPHERAL INITIALIZATION
 * ============================================================================ */

static void App_Init(void)
{
    MX_GPIO_Init();
    MX_SPI1_Init();
    MX_USB_OTG_FS_Init();

    /* Initialize signal filter pipeline */
    Filter_Init(&filter_state);

    /* Set initial application state */
    app_state = APP_STATE_INIT;
}

/* ============================================================================
 * STATE MACHINE
 * ============================================================================ */

static void App_RunStateMachine(void)
{
    switch (app_state)
    {
        case APP_STATE_INIT:     App_StateInit();    break;
        case APP_STATE_USB_WAIT: App_StateUsbWait(); break;
        case APP_STATE_IDLE:     App_StateIdle();    break;
        case APP_STATE_ACTIVE:   App_StateActive();  break;
        case APP_STATE_ERROR:    App_StateError();   break;
        default:                 app_state = APP_STATE_ERROR; break;
    }

    App_UpdateLEDs();
}

/* ----------------------------------------------------------------------------
 * STATE: INIT
 * Verify accelerometer, run self-test, then wait for USB enumeration
 * ---------------------------------------------------------------------------- */
static void App_StateInit(void)
{
    HAL_Delay(SELF_TEST_DELAY_MS);  /* Let power rails settle */

    /* Configure accelerometer */
    accel_config.odr       = LIS3DSH_ODR_400HZ;
    accel_config.fullscale = LIS3DSH_FULLSCALE_2G;
    accel_config.filter_bw = LIS3DSH_FILTER_BW_200HZ;

    /* Initialize LIS3DSHTR */
    if (LIS3DSH_Init(&hspi1, &accel_config) != LIS3DSH_OK)
    {
        app_state = APP_STATE_ERROR;
        return;
    }

    /* Run built-in self-test */
    if (LIS3DSH_SelfTest() != LIS3DSH_OK)
    {
        app_state = APP_STATE_ERROR;
        return;
    }

    /* Self-test passed — move to USB wait */
    app_state = APP_STATE_USB_WAIT;
}

/* ----------------------------------------------------------------------------
 * STATE: USB_WAIT
 * Wait for USB host to enumerate the device (timeout = 5 seconds)
 * ---------------------------------------------------------------------------- */
static void App_StateUsbWait(void)
{
    static uint32_t usb_wait_start = 0;
    static bool     wait_started   = false;

    if (!wait_started)
    {
        usb_wait_start = HAL_GetTick();
        wait_started   = true;
    }

    /* Check if USB is enumerated */
    if (hUsbDeviceFS.dev_state == USBD_STATE_CONFIGURED)
    {
        HID_Mouse_Init(&hUsbDeviceFS);
        wait_started = false;
        app_state    = APP_STATE_IDLE;
        return;
    }

    /* Blink orange LED to show we're waiting */
    if ((HAL_GetTick() % 500) < 250)
        LED_ON(LED_ORANGE_PIN);
    else
        LED_OFF(LED_ORANGE_PIN);

    /* Timeout after 5 seconds → error */
    if ((HAL_GetTick() - usb_wait_start) > 5000)
    {
        wait_started = false;
        app_state    = APP_STATE_ERROR;
    }
}

/* ----------------------------------------------------------------------------
 * STATE: IDLE
 * USB connected, monitoring for movement
 * ---------------------------------------------------------------------------- */
static void App_StateIdle(void)
{
    /* Transition to active when USB is ready */
    if (hUsbDeviceFS.dev_state == USBD_STATE_CONFIGURED)
    {
        app_state = APP_STATE_ACTIVE;
    }
}

/* ----------------------------------------------------------------------------
 * STATE: ACTIVE
 * Core application loop: read sensor → filter → send HID report
 * ---------------------------------------------------------------------------- */
static void App_StateActive(void)
{
    /* Check USB is still connected */
    if (hUsbDeviceFS.dev_state != USBD_STATE_CONFIGURED)
    {
        app_state = APP_STATE_USB_WAIT;
        return;
    }

    /* Rate-limit to HID_REPORT_INTERVAL_MS (100Hz) */
    uint32_t now = HAL_GetTick();
    if ((now - last_report_tick) < HID_REPORT_INTERVAL_MS)
        return;
    last_report_tick = now;

    /* Wait for accelerometer new data ready */
    if (!LIS3DSH_DataReady())
        return;

    /* Read raw accelerometer data */
    LIS3DSH_RawData_t raw_data = {0};
    if (LIS3DSH_ReadRawData(&raw_data) != LIS3DSH_OK)
        return;

    /* Process through signal filter pipeline */
    FilterOutput_t cursor = {0};
    Filter_Process(&filter_state, raw_data.x, raw_data.y, &cursor);

    /* Read user button (PA0 — active HIGH, with debounce) */
    uint8_t buttons = HID_MOUSE_BTN_NONE;
    bool btn_pressed = App_IsButtonPressed();

    if (btn_pressed && !btn_was_pressed)
    {
        buttons      = HID_MOUSE_BTN_LEFT;
        btn_was_pressed = true;
    }
    else if (!btn_pressed && btn_was_pressed)
    {
        /* Button released — send release report */
        HID_Mouse_Release(&hUsbDeviceFS);
        btn_was_pressed = false;
        return;
    }

    /* Build and send HID mouse report */
    HID_MouseReport_t report = {0};
    report.buttons = buttons;
    report.x       = cursor.dx;
    report.y       = cursor.dy;
    report.scroll  = 0;

    HID_Mouse_SendReport(&hUsbDeviceFS, &report);
}

/* ----------------------------------------------------------------------------
 * STATE: ERROR
 * Flash red LED rapidly to indicate fault condition
 * ---------------------------------------------------------------------------- */
static void App_StateError(void)
{
    ALL_LEDS_OFF();

    /* Rapid red blink pattern (SOS-style): error is visible */
    for (uint8_t i = 0; i < 6; i++)
    {
        LED_TOGGLE(LED_RED_PIN);
        HAL_Delay(150);
    }
    HAL_Delay(500);
}

/* ============================================================================
 * HELPER FUNCTIONS
 * ============================================================================ */

/**
 * @brief Read user button with software debounce
 *        PA0 — active HIGH (from schematic, pulled to GND normally)
 */
static bool App_IsButtonPressed(void)
{
    if (HAL_GPIO_ReadPin(USER_BTN_PORT, USER_BTN_PIN) == GPIO_PIN_SET)
    {
        if ((HAL_GetTick() - last_btn_tick) > BTN_DEBOUNCE_MS)
        {
            last_btn_tick = HAL_GetTick();
            return true;
        }
    }
    return false;
}

/**
 * @brief Update LED states to reflect current application state and activity
 */
static void App_UpdateLEDs(void)
{
    switch (app_state)
    {
        case APP_STATE_INIT:
            /* All LEDs off during init */
            ALL_LEDS_OFF();
            break;

        case APP_STATE_USB_WAIT:
            /* Orange blink handled in state function */
            break;

        case APP_STATE_IDLE:
            /* Green solid = USB connected but no movement */
            LED_ON(LED_GREEN_PIN);
            LED_OFF(LED_ORANGE_PIN);
            LED_OFF(LED_RED_PIN);
            LED_OFF(LED_BLUE_PIN);
            break;

        case APP_STATE_ACTIVE:
        {
            /* Green = USB connected */
            LED_ON(LED_GREEN_PIN);
            /* Orange/Red toggle based on active movement axis */
            if (btn_was_pressed)
                LED_ON(LED_BLUE_PIN);   /* Blue = click active */
            else
                LED_OFF(LED_BLUE_PIN);
            break;
        }

        case APP_STATE_ERROR:
            /* Handled inside App_StateError */
            break;

        default:
            ALL_LEDS_OFF();
            break;
    }
}

/* ============================================================================
 * PERIPHERAL CONFIGURATION
 * ============================================================================ */

/**
 * @brief GPIO Initialization
 *        Configures LEDs (PD12-15), User Button (PA0),
 *        SPI1 pins (PA5/PA6/PA7), CS pin (PE3)
 */
static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* Enable GPIO clocks */
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_GPIOE_CLK_ENABLE();

    /* Configure LED pins PD12, PD13, PD14, PD15 as outputs */
    GPIO_InitStruct.Pin   = LED_GREEN_PIN | LED_ORANGE_PIN |
                            LED_RED_PIN   | LED_BLUE_PIN;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(LED_GPIO_PORT, &GPIO_InitStruct);
    ALL_LEDS_OFF();

    /* Configure User Button PA0 as input (active HIGH) */
    GPIO_InitStruct.Pin  = USER_BTN_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(USER_BTN_PORT, &GPIO_InitStruct);

    /* Configure SPI1 pins: PA5 (SCK), PA6 (MISO), PA7 (MOSI) */
    GPIO_InitStruct.Pin       = GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull      = GPIO_NOPULL;
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF5_SPI1;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* Configure PE3 as CS (chip select) output for LIS3DSHTR */
    GPIO_InitStruct.Pin   = GPIO_PIN_3;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);
    /* CS starts HIGH (deselected) */
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_3, GPIO_PIN_SET);
}

/**
 * @brief SPI1 Initialization
 *        Mode 3 (CPOL=1, CPHA=1) as required by LIS3DSHTR datasheet
 *        Clock: APB2 / 8 = 10.5 MHz (within LIS3DSH 10MHz max SPI clock)
 */
static void MX_SPI1_Init(void)
{
    __HAL_RCC_SPI1_CLK_ENABLE();

    hspi1.Instance               = SPI1;
    hspi1.Init.Mode              = SPI_MODE_MASTER;
    hspi1.Init.Direction         = SPI_DIRECTION_2LINES;
    hspi1.Init.DataSize          = SPI_DATASIZE_8BIT;
    hspi1.Init.CLKPolarity       = SPI_POLARITY_HIGH;   /* CPOL = 1           */
    hspi1.Init.CLKPhase          = SPI_PHASE_2EDGE;     /* CPHA = 1 (Mode 3)  */
    hspi1.Init.NSS               = SPI_NSS_SOFT;        /* CS managed by GPIO */
    hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_8; /* ~10.5 MHz      */
    hspi1.Init.FirstBit          = SPI_FIRSTBIT_MSB;
    hspi1.Init.TIMode            = SPI_TIMODE_DISABLE;
    hspi1.Init.CRCCalculation    = SPI_CRCCALCULATION_DISABLE;

    if (HAL_SPI_Init(&hspi1) != HAL_OK)
        Error_Handler();
}

/**
 * @brief USB OTG FS Device Initialization
 *        Configures USB as HID device using STM32 USB device library
 */
static void MX_USB_OTG_FS_Init(void)
{
    USBD_Init(&hUsbDeviceFS, &FS_Desc, DEVICE_FS);
    USBD_RegisterClass(&hUsbDeviceFS, &USBD_HID);
    USBD_Start(&hUsbDeviceFS);
}

/**
 * @brief System Clock Configuration
 *        HSE (8MHz on board) → PLL → SYSCLK = 168 MHz
 *        USB clock = 48 MHz (from PLLQ divider)
 */
void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct   = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct   = {0};

    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

    /* HSE + PLL configuration */
    RCC_OscInitStruct.OscillatorType      = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState            = RCC_HSE_ON;
    RCC_OscInitStruct.PLL.PLLState        = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource       = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLM            = 8;   /* 8MHz / 8 = 1MHz VCO input */
    RCC_OscInitStruct.PLL.PLLN            = 336; /* 1MHz * 336 = 336MHz VCO   */
    RCC_OscInitStruct.PLL.PLLP            = RCC_PLLP_DIV2; /* 336/2 = 168MHz */
    RCC_OscInitStruct.PLL.PLLQ            = 7;   /* 336/7 = 48MHz for USB     */

    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
        Error_Handler();

    /* Bus clock configuration */
    RCC_ClkInitStruct.ClockType      = RCC_CLOCKTYPE_HCLK  |
                                       RCC_CLOCKTYPE_SYSCLK |
                                       RCC_CLOCKTYPE_PCLK1  |
                                       RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider  = RCC_SYSCLK_DIV1;  /* AHB  = 168 MHz   */
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;    /* APB1 =  42 MHz   */
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;    /* APB2 =  84 MHz   */

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
        Error_Handler();
}

/**
 * @brief Error Handler — halts execution with red LED on
 */
static void Error_Handler(void)
{
    ALL_LEDS_OFF();
    LED_ON(LED_RED_PIN);
    while (1) { /* Halt */ }
}
