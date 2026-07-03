/**
 ******************************************************************************
 * @file    lis3dsh.h
 * @brief   LIS3DSHTR MEMS Accelerometer Driver - Register Map & API
 *
 * @details SPI1 communication driver for the onboard LIS3DSHTR accelerometer
 *          on the STM32F407G-DISC1 board.
 *
 *          Hardware connections (from board schematic):
 *            SCK  → PA5 (SPI1_SCK)
 *            MOSI → PA7 (SPI1_MOSI)
 *            MISO → PA6 (SPI1_MISO)
 *            CS   → PE3 (GPIO Output)
 *            INT1 → PE0 (GPIO Input)
 *            INT2 → PE1 (GPIO Input)
 *
 * @author  Your Name
 * @date    2024
 ******************************************************************************
 */

#ifndef LIS3DSH_H
#define LIS3DSH_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f4xx_hal.h"
#include <stdint.h>
#include <stdbool.h>

/* ============================================================================
 * REGISTER MAP
 * ============================================================================ */

#define LIS3DSH_REG_INFO1           0x0D  /* Information register 1           */
#define LIS3DSH_REG_INFO2           0x0E  /* Information register 2           */
#define LIS3DSH_REG_WHO_AM_I        0x0F  /* Device identification register   */
#define LIS3DSH_REG_CTRL_REG3       0x23  /* Control register 3               */
#define LIS3DSH_REG_CTRL_REG4       0x20  /* Control register 4 (ODR, axes)   */
#define LIS3DSH_REG_CTRL_REG5       0x24  /* Control register 5 (scale, AA)   */
#define LIS3DSH_REG_CTRL_REG6       0x25  /* Control register 6               */
#define LIS3DSH_REG_STATUS          0x27  /* Status register                  */
#define LIS3DSH_REG_OUT_X_L         0x28  /* X-axis output LSB                */
#define LIS3DSH_REG_OUT_X_H         0x29  /* X-axis output MSB                */
#define LIS3DSH_REG_OUT_Y_L         0x2A  /* Y-axis output LSB                */
#define LIS3DSH_REG_OUT_Y_H         0x2B  /* Y-axis output MSB                */
#define LIS3DSH_REG_OUT_Z_L         0x2C  /* Z-axis output LSB                */
#define LIS3DSH_REG_OUT_Z_H         0x2D  /* Z-axis output MSB                */

/* ============================================================================
 * REGISTER BIT DEFINITIONS
 * ============================================================================ */

/* WHO_AM_I expected value */
#define LIS3DSH_WHO_AM_I_VALUE      0x3F

/* CTRL_REG4: Output Data Rate (ODR) */
#define LIS3DSH_ODR_POWER_DOWN      0x00  /* Power down mode                  */
#define LIS3DSH_ODR_3_125HZ         0x10  /* 3.125 Hz                         */
#define LIS3DSH_ODR_6_25HZ          0x20  /* 6.25 Hz                          */
#define LIS3DSH_ODR_12_5HZ          0x30  /* 12.5 Hz                          */
#define LIS3DSH_ODR_25HZ            0x40  /* 25 Hz                            */
#define LIS3DSH_ODR_50HZ            0x50  /* 50 Hz                            */
#define LIS3DSH_ODR_100HZ           0x60  /* 100 Hz                           */
#define LIS3DSH_ODR_400HZ           0x70  /* 400 Hz (used in this project)    */
#define LIS3DSH_ODR_800HZ           0x80  /* 800 Hz                           */
#define LIS3DSH_ODR_1600HZ          0x90  /* 1600 Hz                          */

/* CTRL_REG4: Axis enable */
#define LIS3DSH_AXIS_X_ENABLE       0x01
#define LIS3DSH_AXIS_Y_ENABLE       0x02
#define LIS3DSH_AXIS_Z_ENABLE       0x04
#define LIS3DSH_AXIS_ALL_ENABLE     0x07

/* CTRL_REG5: Full-Scale Selection */
#define LIS3DSH_FULLSCALE_2G        0x00  /* ±2g (most sensitive)             */
#define LIS3DSH_FULLSCALE_4G        0x08  /* ±4g                              */
#define LIS3DSH_FULLSCALE_6G        0x10  /* ±6g                              */
#define LIS3DSH_FULLSCALE_8G        0x18  /* ±8g                              */
#define LIS3DSH_FULLSCALE_16G       0x20  /* ±16g                             */

/* CTRL_REG5: Anti-Aliasing filter bandwidth */
#define LIS3DSH_FILTER_BW_800HZ     0x00
#define LIS3DSH_FILTER_BW_200HZ     0x40
#define LIS3DSH_FILTER_BW_400HZ     0x80
#define LIS3DSH_FILTER_BW_50HZ      0xC0

/* STATUS register bits */
#define LIS3DSH_STATUS_ZYXDA        0x08  /* X,Y,Z-axis new data available    */

/* SPI Read/Write bit */
#define LIS3DSH_SPI_READ            0x80  /* OR with address to indicate read */
#define LIS3DSH_SPI_WRITE           0x00

/* SPI Multi-byte read (auto-increment address) */
#define LIS3DSH_SPI_MULTI_BYTE      0x40

/* ============================================================================
 * SENSITIVITY (LSB/mg) for each full-scale range
 * ============================================================================ */
#define LIS3DSH_SENSITIVITY_2G      0.06f   /* mg/digit at ±2g                */
#define LIS3DSH_SENSITIVITY_4G      0.12f   /* mg/digit at ±4g                */
#define LIS3DSH_SENSITIVITY_6G      0.18f   /* mg/digit at ±6g                */
#define LIS3DSH_SENSITIVITY_8G      0.24f   /* mg/digit at ±8g                */
#define LIS3DSH_SENSITIVITY_16G     0.73f   /* mg/digit at ±16g               */

/* ============================================================================
 * GPIO DEFINITIONS (from schematic)
 * ============================================================================ */
#define LIS3DSH_CS_PIN              GPIO_PIN_3
#define LIS3DSH_CS_PORT             GPIOE
#define LIS3DSH_CS_LOW()            HAL_GPIO_WritePin(LIS3DSH_CS_PORT, LIS3DSH_CS_PIN, GPIO_PIN_RESET)
#define LIS3DSH_CS_HIGH()           HAL_GPIO_WritePin(LIS3DSH_CS_PORT, LIS3DSH_CS_PIN, GPIO_PIN_SET)

/* ============================================================================
 * STRUCTURES
 * ============================================================================ */

/**
 * @brief Raw accelerometer data (in LSB units, 16-bit signed)
 */
typedef struct
{
    int16_t x;
    int16_t y;
    int16_t z;
} LIS3DSH_RawData_t;

/**
 * @brief Scaled accelerometer data (in mg)
 */
typedef struct
{
    float x_mg;
    float y_mg;
    float z_mg;
} LIS3DSH_ScaledData_t;

/**
 * @brief Driver configuration structure
 */
typedef struct
{
    uint8_t odr;           /* Output Data Rate (LIS3DSH_ODR_xxx)             */
    uint8_t fullscale;     /* Full-scale range (LIS3DSH_FULLSCALE_xxx)        */
    uint8_t filter_bw;     /* Anti-aliasing filter BW (LIS3DSH_FILTER_BW_xxx)*/
    float   sensitivity;   /* Sensitivity in mg/digit (auto-set on init)      */
} LIS3DSH_Config_t;

/**
 * @brief Driver status codes
 */
typedef enum
{
    LIS3DSH_OK          = 0x00,
    LIS3DSH_ERROR       = 0x01,
    LIS3DSH_WHO_AM_I_FAIL = 0x02,
    LIS3DSH_DATA_NOT_READY = 0x03,
    LIS3DSH_SELF_TEST_FAIL = 0x04,
} LIS3DSH_Status_t;

/* ============================================================================
 * PUBLIC API
 * ============================================================================ */

/**
 * @brief  Initialize the LIS3DSHTR accelerometer
 * @param  hspi   Pointer to SPI handle (SPI1)
 * @param  config Pointer to configuration structure
 * @retval LIS3DSH_Status_t
 */
LIS3DSH_Status_t LIS3DSH_Init(SPI_HandleTypeDef *hspi, LIS3DSH_Config_t *config);

/**
 * @brief  Read WHO_AM_I register to verify communication
 * @param  id Pointer to store device ID
 * @retval LIS3DSH_Status_t
 */
LIS3DSH_Status_t LIS3DSH_ReadWhoAmI(uint8_t *id);

/**
 * @brief  Read raw 16-bit X, Y, Z data from output registers
 * @param  data Pointer to raw data structure
 * @retval LIS3DSH_Status_t
 */
LIS3DSH_Status_t LIS3DSH_ReadRawData(LIS3DSH_RawData_t *data);

/**
 * @brief  Read scaled data in mg units
 * @param  data Pointer to scaled data structure
 * @retval LIS3DSH_Status_t
 */
LIS3DSH_Status_t LIS3DSH_ReadScaledData(LIS3DSH_ScaledData_t *data);

/**
 * @brief  Check if new data is available (STATUS register ZYXDA bit)
 * @retval true if new data available, false otherwise
 */
bool LIS3DSH_DataReady(void);

/**
 * @brief  Run built-in self-test routine (verifies sensor is functional)
 * @retval LIS3DSH_Status_t (LIS3DSH_OK = pass, LIS3DSH_SELF_TEST_FAIL = fail)
 */
LIS3DSH_Status_t LIS3DSH_SelfTest(void);

/**
 * @brief  Write a single byte to a register
 * @param  reg   Register address
 * @param  value Value to write
 * @retval LIS3DSH_Status_t
 */
LIS3DSH_Status_t LIS3DSH_WriteReg(uint8_t reg, uint8_t value);

/**
 * @brief  Read a single byte from a register
 * @param  reg  Register address
 * @param  data Pointer to store read byte
 * @retval LIS3DSH_Status_t
 */
LIS3DSH_Status_t LIS3DSH_ReadReg(uint8_t reg, uint8_t *data);

#ifdef __cplusplus
}
#endif

#endif /* LIS3DSH_H */
