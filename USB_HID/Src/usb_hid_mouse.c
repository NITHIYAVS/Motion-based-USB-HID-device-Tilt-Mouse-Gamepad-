/**
 ******************************************************************************
 * @file    usb_hid_mouse.c
 * @brief   USB HID Mouse Device Layer Implementation
 *
 * @author  Your Name
 * @date    2024
 ******************************************************************************
 */

#include "usb_hid_mouse.h"
#include <string.h>

/* ============================================================================
 * PRIVATE VARIABLES
 * ============================================================================ */

static USBD_HandleTypeDef *_pdev       = NULL;
static HID_USB_State_t     _usb_state  = HID_USB_DISCONNECTED;

/* ============================================================================
 * PUBLIC API IMPLEMENTATION
 * ============================================================================ */

HAL_StatusTypeDef HID_Mouse_Init(USBD_HandleTypeDef *pdev)
{
    if (pdev == NULL) return HAL_ERROR;
    _pdev      = pdev;
    _usb_state = HID_USB_CONNECTED;
    return HAL_OK;
}

HAL_StatusTypeDef HID_Mouse_SendReport(USBD_HandleTypeDef *pdev,
                                        HID_MouseReport_t  *report)
{
    if (pdev == NULL || report == NULL)      return HAL_ERROR;
    if (pdev->dev_state != USBD_STATE_CONFIGURED) return HAL_BUSY;

    uint8_t result = USBD_HID_SendReport(pdev, (uint8_t *)report,
                                          sizeof(HID_MouseReport_t));
    return (result == USBD_OK) ? HAL_OK : HAL_BUSY;
}

HAL_StatusTypeDef HID_Mouse_Move(USBD_HandleTypeDef *pdev, int8_t dx, int8_t dy)
{
    HID_MouseReport_t report = {0};
    report.buttons = HID_MOUSE_BTN_NONE;
    report.x       = dx;
    report.y       = dy;
    report.scroll  = 0;
    return HID_Mouse_SendReport(pdev, &report);
}

HAL_StatusTypeDef HID_Mouse_Click(USBD_HandleTypeDef *pdev, uint8_t buttons)
{
    HID_MouseReport_t report = {0};
    report.buttons = buttons;
    report.x       = 0;
    report.y       = 0;
    report.scroll  = 0;
    return HID_Mouse_SendReport(pdev, &report);
}

HAL_StatusTypeDef HID_Mouse_Release(USBD_HandleTypeDef *pdev)
{
    return HID_Mouse_Click(pdev, HID_MOUSE_BTN_NONE);
}

HID_USB_State_t HID_Mouse_GetState(void)
{
    return _usb_state;
}

bool HID_Mouse_IsReady(USBD_HandleTypeDef *pdev)
{
    if (pdev == NULL) return false;
    USBD_HID_HandleTypeDef *hhid = (USBD_HID_HandleTypeDef *)pdev->pClassData;
    if (hhid == NULL) return false;
    return (hhid->state == HID_IDLE);
}
