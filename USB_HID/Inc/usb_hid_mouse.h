/**
 ******************************************************************************
 * @file    usb_hid_mouse.h
 * @brief   USB HID Mouse Device Layer - Descriptor & Report API
 *
 * @details Implements a USB Human Interface Device (HID) mouse using the
 *          STM32F407's USB OTG Full-Speed peripheral on PA9/PA10/PA11/PA12.
 *
 *          The board enumerates as a standard 3-button mouse — no PC driver
 *          installation required on Windows, Linux, or macOS.
 *
 *          HID Report structure (4 bytes per report):
 *            Byte 0: Button state (bit0=left, bit1=right, bit2=middle)
 *            Byte 1: X displacement (int8_t, pixels)
 *            Byte 2: Y displacement (int8_t, pixels)
 *            Byte 3: Scroll wheel   (int8_t, not used here)
 *
 * @author  Your Name
 * @date    2024
 ******************************************************************************
 */

#ifndef USB_HID_MOUSE_H
#define USB_HID_MOUSE_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f4xx_hal.h"
#include "usbd_hid.h"
#include <stdint.h>
#include <stdbool.h>

/* ============================================================================
 * BUTTON BIT MASKS
 * ============================================================================ */
#define HID_MOUSE_BTN_NONE          0x00
#define HID_MOUSE_BTN_LEFT          0x01
#define HID_MOUSE_BTN_RIGHT         0x02
#define HID_MOUSE_BTN_MIDDLE        0x04

/* ============================================================================
 * STRUCTURES
 * ============================================================================ */

/**
 * @brief USB HID Mouse Report (4 bytes, matches HID report descriptor)
 */
typedef struct __attribute__((packed))
{
    uint8_t buttons;   /* Button states (bitmask)                */
    int8_t  x;         /* X displacement in pixels               */
    int8_t  y;         /* Y displacement in pixels               */
    int8_t  scroll;    /* Scroll wheel                           */
} HID_MouseReport_t;

/**
 * @brief USB HID Mouse connection state
 */
typedef enum
{
    HID_USB_DISCONNECTED = 0,
    HID_USB_CONNECTED    = 1,
    HID_USB_SUSPENDED    = 2,
} HID_USB_State_t;

/* ============================================================================
 * PUBLIC API
 * ============================================================================ */

/**
 * @brief  Initialize USB HID Mouse (call after USBD_Init)
 * @param  pdev Pointer to USB device handle
 * @retval HAL_OK on success
 */
HAL_StatusTypeDef HID_Mouse_Init(USBD_HandleTypeDef *pdev);

/**
 * @brief  Send a mouse movement/click report to the host PC
 * @param  pdev    USB device handle
 * @param  report  Pointer to populated HID_MouseReport_t
 * @retval HAL_OK if report sent, HAL_BUSY if USB is busy
 */
HAL_StatusTypeDef HID_Mouse_SendReport(USBD_HandleTypeDef *pdev,
                                        HID_MouseReport_t  *report);

/**
 * @brief  Convenience: send a move-only report (no button change)
 * @param  pdev  USB device handle
 * @param  dx    X delta in pixels
 * @param  dy    Y delta in pixels
 */
HAL_StatusTypeDef HID_Mouse_Move(USBD_HandleTypeDef *pdev, int8_t dx, int8_t dy);

/**
 * @brief  Convenience: send a button press report (no movement)
 * @param  pdev     USB device handle
 * @param  buttons  Button bitmask (HID_MOUSE_BTN_xxx)
 */
HAL_StatusTypeDef HID_Mouse_Click(USBD_HandleTypeDef *pdev, uint8_t buttons);

/**
 * @brief  Send a button release report (all buttons released)
 * @param  pdev  USB device handle
 */
HAL_StatusTypeDef HID_Mouse_Release(USBD_HandleTypeDef *pdev);

/**
 * @brief  Get current USB connection state
 * @retval HID_USB_State_t
 */
HID_USB_State_t HID_Mouse_GetState(void);

/**
 * @brief  Check if USB is ready to send a new report
 *         (false when previous report is still being transmitted)
 * @retval true if ready
 */
bool HID_Mouse_IsReady(USBD_HandleTypeDef *pdev);

#ifdef __cplusplus
}
#endif

#endif /* USB_HID_MOUSE_H */
