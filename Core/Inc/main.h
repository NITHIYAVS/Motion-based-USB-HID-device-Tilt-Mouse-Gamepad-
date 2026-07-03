/**
 ******************************************************************************
 * @file    main.h
 * @brief   Main Application Header — STM32F407 USB HID Tilt Mouse
 *
 * @author  Your Name
 * @date    2024
 ******************************************************************************
 */

#ifndef MAIN_H
#define MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f4xx_hal.h"
#include "lis3dsh.h"
#include "signal_filter.h"
#include "usb_hid_mouse.h"

/* ============================================================================
 * LED GPIO DEFINITIONS (from schematic)
 * ============================================================================ */
#define LED_GREEN_PIN       GPIO_PIN_12   /* LD4 — USB connected indicator     */
#define LED_ORANGE_PIN      GPIO_PIN_13   /* LD3 — X-axis movement             */
#define LED_RED_PIN         GPIO_PIN_14   /* LD5 — Y-axis movement             */
#define LED_BLUE_PIN        GPIO_PIN_15   /* LD6 — Button click indicator      */
#define LED_GPIO_PORT       GPIOD

/* ============================================================================
 * USER BUTTON (from schematic — PA0, active HIGH)
 * ============================================================================ */
#define USER_BTN_PIN        GPIO_PIN_0
#define USER_BTN_PORT       GPIOA

/* ============================================================================
 * APPLICATION TIMING
 * ============================================================================ */
#define HID_REPORT_INTERVAL_MS      10    /* Send HID report every 10ms = 100Hz*/
#define BTN_DEBOUNCE_MS             20    /* Button debounce period            */
#define SELF_TEST_DELAY_MS          100   /* Wait after power-on before test   */

/* ============================================================================
 * APPLICATION STATE MACHINE
 * ============================================================================ */
typedef enum
{
    APP_STATE_INIT      = 0,   /* Startup, peripheral init, self-test        */
    APP_STATE_IDLE      = 1,   /* USB connected, waiting for movement        */
    APP_STATE_ACTIVE    = 2,   /* Actively sending cursor movement reports   */
    APP_STATE_ERROR     = 3,   /* Initialization or self-test failed         */
    APP_STATE_USB_WAIT  = 4,   /* Waiting for USB enumeration                */
} App_State_t;

/* ============================================================================
 * LED HELPER MACROS
 * ============================================================================ */
#define LED_ON(pin)    HAL_GPIO_WritePin(LED_GPIO_PORT, pin, GPIO_PIN_SET)
#define LED_OFF(pin)   HAL_GPIO_WritePin(LED_GPIO_PORT, pin, GPIO_PIN_RESET)
#define LED_TOGGLE(pin) HAL_GPIO_TogglePin(LED_GPIO_PORT, pin)
#define ALL_LEDS_OFF() HAL_GPIO_WritePin(LED_GPIO_PORT, \
                        LED_GREEN_PIN | LED_ORANGE_PIN | \
                        LED_RED_PIN   | LED_BLUE_PIN,   GPIO_PIN_RESET)

/* ============================================================================
 * FUNCTION PROTOTYPES
 * ============================================================================ */
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_SPI1_Init(void);
static void MX_USB_OTG_FS_Init(void);
static void Error_Handler(void);

#ifdef __cplusplus
}
#endif

#endif /* MAIN_H */
