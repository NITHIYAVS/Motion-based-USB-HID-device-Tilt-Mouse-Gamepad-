/**
 ******************************************************************************
 * @file    lis3dsh.c
 * @brief   LIS3DSHTR MEMS Accelerometer SPI Driver Implementation
 *
 * @details Implements full SPI1 communication with the onboard LIS3DSHTR
 *          accelerometer. Supports register read/write, burst data read,
 *          data-ready polling, and built-in self-test.
 *
 * @author  Your Name
 * @date    2024
 ******************************************************************************
 */

#include "lis3dsh.h"
#include <math.h>
#include <string.h>

/* ============================================================================
 * PRIVATE VARIABLES
 * ============================================================================ */

static SPI_HandleTypeDef *_hspi       = NULL;
static LIS3DSH_Config_t   _config     = {0};
static bool               _initialized = false;

/* ============================================================================
 * PRIVATE HELPER FUNCTIONS
 * ============================================================================ */

/**
 * @brief  Send one byte over SPI (blocking, with CS management)
 */
static LIS3DSH_Status_t SPI_Transmit(uint8_t *tx, uint8_t *rx, uint16_t len)
{
    HAL_StatusTypeDef ret;
    LIS3DSH_CS_LOW();
    ret = HAL_SPI_TransmitReceive(_hspi, tx, rx, len, HAL_MAX_DELAY);
    LIS3DSH_CS_HIGH();
    return (ret == HAL_OK) ? LIS3DSH_OK : LIS3DSH_ERROR;
}

/* ============================================================================
 * PUBLIC API IMPLEMENTATION
 * ============================================================================ */

/**
 * @brief Initialize the LIS3DSHTR accelerometer
 */
LIS3DSH_Status_t LIS3DSH_Init(SPI_HandleTypeDef *hspi, LIS3DSH_Config_t *config)
{
    LIS3DSH_Status_t status;
    uint8_t who_am_i = 0;

    if (hspi == NULL || config == NULL)
        return LIS3DSH_ERROR;

    _hspi   = hspi;
    _config = *config;

    /* CS pin starts HIGH (deselected) */
    LIS3DSH_CS_HIGH();
    HAL_Delay(10);

    /* Step 1: Verify device identity */
    status = LIS3DSH_ReadWhoAmI(&who_am_i);
    if (status != LIS3DSH_OK)
        return status;
    if (who_am_i != LIS3DSH_WHO_AM_I_VALUE)
        return LIS3DSH_WHO_AM_I_FAIL;

    /* Step 2: Configure CTRL_REG4
       - Set ODR (output data rate)
       - Enable X, Y, Z axes */
    uint8_t ctrl4 = _config.odr | LIS3DSH_AXIS_ALL_ENABLE;
    status = LIS3DSH_WriteReg(LIS3DSH_REG_CTRL_REG4, ctrl4);
    if (status != LIS3DSH_OK) return status;

    /* Step 3: Configure CTRL_REG5
       - Set full-scale range
       - Set anti-aliasing filter bandwidth */
    uint8_t ctrl5 = _config.fullscale | _config.filter_bw;
    status = LIS3DSH_WriteReg(LIS3DSH_REG_CTRL_REG5, ctrl5);
    if (status != LIS3DSH_OK) return status;

    /* Step 4: Set sensitivity based on full-scale selection */
    switch (_config.fullscale)
    {
        case LIS3DSH_FULLSCALE_2G:  _config.sensitivity = LIS3DSH_SENSITIVITY_2G;  break;
        case LIS3DSH_FULLSCALE_4G:  _config.sensitivity = LIS3DSH_SENSITIVITY_4G;  break;
        case LIS3DSH_FULLSCALE_6G:  _config.sensitivity = LIS3DSH_SENSITIVITY_6G;  break;
        case LIS3DSH_FULLSCALE_8G:  _config.sensitivity = LIS3DSH_SENSITIVITY_8G;  break;
        case LIS3DSH_FULLSCALE_16G: _config.sensitivity = LIS3DSH_SENSITIVITY_16G; break;
        default:                    _config.sensitivity = LIS3DSH_SENSITIVITY_2G;  break;
    }

    HAL_Delay(20); /* Wait for sensor to stabilize */
    _initialized = true;

    return LIS3DSH_OK;
}

/**
 * @brief Read WHO_AM_I register
 */
LIS3DSH_Status_t LIS3DSH_ReadWhoAmI(uint8_t *id)
{
    return LIS3DSH_ReadReg(LIS3DSH_REG_WHO_AM_I, id);
}

/**
 * @brief Read raw 16-bit X, Y, Z acceleration data
 *        Uses burst read (6 bytes starting from OUT_X_L)
 */
LIS3DSH_Status_t LIS3DSH_ReadRawData(LIS3DSH_RawData_t *data)
{
    if (!_initialized || data == NULL)
        return LIS3DSH_ERROR;

    uint8_t tx[7] = {0};
    uint8_t rx[7] = {0};

    /* Set read bit + multi-byte bit + start address */
    tx[0] = LIS3DSH_SPI_READ | LIS3DSH_SPI_MULTI_BYTE | LIS3DSH_REG_OUT_X_L;

    LIS3DSH_CS_LOW();
    HAL_SPI_TransmitReceive(_hspi, tx, rx, 7, HAL_MAX_DELAY);
    LIS3DSH_CS_HIGH();

    /* Combine LSB and MSB for each axis (little-endian) */
    data->x = (int16_t)((rx[2] << 8) | rx[1]);
    data->y = (int16_t)((rx[4] << 8) | rx[3]);
    data->z = (int16_t)((rx[6] << 8) | rx[5]);

    return LIS3DSH_OK;
}

/**
 * @brief Read acceleration data scaled to mg units
 */
LIS3DSH_Status_t LIS3DSH_ReadScaledData(LIS3DSH_ScaledData_t *data)
{
    LIS3DSH_RawData_t raw = {0};
    LIS3DSH_Status_t  status;

    status = LIS3DSH_ReadRawData(&raw);
    if (status != LIS3DSH_OK)
        return status;

    data->x_mg = (float)raw.x * _config.sensitivity;
    data->y_mg = (float)raw.y * _config.sensitivity;
    data->z_mg = (float)raw.z * _config.sensitivity;

    return LIS3DSH_OK;
}

/**
 * @brief Poll STATUS register to check if new data is ready
 */
bool LIS3DSH_DataReady(void)
{
    uint8_t status_reg = 0;
    LIS3DSH_ReadReg(LIS3DSH_REG_STATUS, &status_reg);
    return (status_reg & LIS3DSH_STATUS_ZYXDA) != 0;
}

/**
 * @brief Run LIS3DSHTR built-in self-test
 *
 * @details Self-test procedure per datasheet (section 3.10):
 *   1. Power on sensor, let it stabilize
 *   2. Read output (normal mode) and average N samples → NOST
 *   3. Enable self-test mode via CTRL_REG5
 *   4. Read output again and average N samples → ST
 *   5. Verify: |ST - NOST| is within spec limits for each axis
 *   6. Disable self-test, restore normal mode
 */
LIS3DSH_Status_t LIS3DSH_SelfTest(void)
{
    /* Self-test output limits (in mg) at ±2g full scale per datasheet */
    const float ST_MIN_MG = 60.0f;   /* Minimum expected delta */
    const float ST_MAX_MG = 1700.0f; /* Maximum expected delta */
    const uint8_t SAMPLES = 5;

    LIS3DSH_RawData_t    raw    = {0};
    LIS3DSH_ScaledData_t nost   = {0};
    LIS3DSH_ScaledData_t st     = {0};
    uint8_t ctrl5_backup        = 0;

    /* Read and backup current CTRL_REG5 */
    LIS3DSH_ReadReg(LIS3DSH_REG_CTRL_REG5, &ctrl5_backup);

    /* Step 1: Collect normal output average */
    for (uint8_t i = 0; i < SAMPLES; i++)
    {
        while (!LIS3DSH_DataReady());
        LIS3DSH_ReadRawData(&raw);
        nost.x_mg += (float)raw.x * _config.sensitivity;
        nost.y_mg += (float)raw.y * _config.sensitivity;
        nost.z_mg += (float)raw.z * _config.sensitivity;
    }
    nost.x_mg /= SAMPLES;
    nost.y_mg /= SAMPLES;
    nost.z_mg /= SAMPLES;

    /* Step 2: Enable self-test (positive) via bit ST1=0, ST2=1 in CTRL_REG5 */
    LIS3DSH_WriteReg(LIS3DSH_REG_CTRL_REG5, ctrl5_backup | 0x02);
    HAL_Delay(80); /* Wait for self-test to settle */

    /* Step 3: Collect self-test output average */
    for (uint8_t i = 0; i < SAMPLES; i++)
    {
        while (!LIS3DSH_DataReady());
        LIS3DSH_ReadRawData(&raw);
        st.x_mg += (float)raw.x * _config.sensitivity;
        st.y_mg += (float)raw.y * _config.sensitivity;
        st.z_mg += (float)raw.z * _config.sensitivity;
    }
    st.x_mg /= SAMPLES;
    st.y_mg /= SAMPLES;
    st.z_mg /= SAMPLES;

    /* Step 4: Restore normal mode */
    LIS3DSH_WriteReg(LIS3DSH_REG_CTRL_REG5, ctrl5_backup);
    HAL_Delay(20);

    /* Step 5: Verify delta is within datasheet spec */
    float dx = fabsf(st.x_mg - nost.x_mg);
    float dy = fabsf(st.y_mg - nost.y_mg);
    float dz = fabsf(st.z_mg - nost.z_mg);

    if ((dx < ST_MIN_MG || dx > ST_MAX_MG) ||
        (dy < ST_MIN_MG || dy > ST_MAX_MG) ||
        (dz < ST_MIN_MG || dz > ST_MAX_MG))
    {
        return LIS3DSH_SELF_TEST_FAIL;
    }

    return LIS3DSH_OK;
}

/**
 * @brief Write a single byte to a register via SPI
 */
LIS3DSH_Status_t LIS3DSH_WriteReg(uint8_t reg, uint8_t value)
{
    uint8_t tx[2] = { LIS3DSH_SPI_WRITE | reg, value };
    uint8_t rx[2] = {0};
    return SPI_Transmit(tx, rx, 2);
}

/**
 * @brief Read a single byte from a register via SPI
 */
LIS3DSH_Status_t LIS3DSH_ReadReg(uint8_t reg, uint8_t *data)
{
    uint8_t tx[2] = { LIS3DSH_SPI_READ | reg, 0xFF };
    uint8_t rx[2] = {0};
    LIS3DSH_Status_t status = SPI_Transmit(tx, rx, 2);
    if (status == LIS3DSH_OK)
        *data = rx[1];
    return status;
}
