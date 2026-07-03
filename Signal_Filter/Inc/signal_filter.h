/**
 ******************************************************************************
 * @file    signal_filter.h
 * @brief   Signal Processing API for Accelerometer Data Smoothing
 *
 * @details Provides a pipeline of filters to convert noisy raw accelerometer
 *          data into smooth, usable mouse cursor deltas:
 *
 *          Raw Data → Moving Average → Dead Zone → IIR Low-Pass → Scaled Output
 *
 * @author  Your Name
 * @date    2024
 ******************************************************************************
 */

#ifndef SIGNAL_FILTER_H
#define SIGNAL_FILTER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/* ============================================================================
 * CONFIGURATION
 * ============================================================================ */

/** Moving average window size (must be power of 2 for efficiency) */
#define FILTER_MA_WINDOW_SIZE       8

/** Dead zone threshold in raw LSB units (±50 = ~0.03g at ±2g scale)
 *  Values within this range are treated as zero (no movement) */
#define FILTER_DEAD_ZONE_THRESHOLD  50

/** IIR Low-pass filter coefficient (0.0 < alpha < 1.0)
 *  Lower = smoother but more lag. 0.3 gives good balance for cursor control. */
#define FILTER_LPF_ALPHA            0.3f

/** Sensitivity multiplier: scales filtered accel value to pixels/report */
#define FILTER_SENSITIVITY_SCALE    8.0f

/** Maximum allowed output value (pixels per HID report) */
#define FILTER_OUTPUT_CLAMP         15

/* ============================================================================
 * STRUCTURES
 * ============================================================================ */

/**
 * @brief State structure for a single axis filter chain
 */
typedef struct
{
    /* Moving Average filter */
    int16_t  ma_buffer[FILTER_MA_WINDOW_SIZE]; /* Circular buffer               */
    uint8_t  ma_index;                          /* Current write index           */
    int32_t  ma_sum;                            /* Running sum for efficiency    */

    /* IIR Low-pass filter */
    float    lpf_output;                        /* Previous LPF output           */

    /* Statistics */
    int32_t  raw_input_last;                    /* Last raw input value          */
    int8_t   output_last;                       /* Last output (pixels)          */
} AxisFilter_t;

/**
 * @brief Complete filter state for X and Y axes
 */
typedef struct
{
    AxisFilter_t x;    /* X-axis filter state */
    AxisFilter_t y;    /* Y-axis filter state */
} FilterState_t;

/**
 * @brief Output of the complete filter pipeline (ready for HID report)
 */
typedef struct
{
    int8_t dx;   /* Horizontal cursor delta (pixels, signed) */
    int8_t dy;   /* Vertical cursor delta   (pixels, signed) */
} FilterOutput_t;

/* ============================================================================
 * PUBLIC API
 * ============================================================================ */

/**
 * @brief  Initialize all filter states to zero
 * @param  state Pointer to FilterState_t
 */
void Filter_Init(FilterState_t *state);

/**
 * @brief  Process a single axis through the full filter pipeline
 *
 * @details Pipeline:
 *          1. Moving average (reduce high-freq noise)
 *          2. Dead zone (eliminate drift/idle noise)
 *          3. IIR Low-pass filter (smooth motion)
 *          4. Sensitivity scaling + clamp (convert to pixel delta)
 *
 * @param  axis   Pointer to axis filter state
 * @param  raw    Raw accelerometer input (int16_t LSB)
 * @retval Filtered output in pixels (int8_t, clamped to ±FILTER_OUTPUT_CLAMP)
 */
int8_t Filter_ProcessAxis(AxisFilter_t *axis, int16_t raw);

/**
 * @brief  Process both X and Y axes and return cursor delta
 * @param  state  Pointer to complete filter state
 * @param  raw_x  Raw X-axis accelerometer value
 * @param  raw_y  Raw Y-axis accelerometer value
 * @param  output Pointer to output structure (dx, dy)
 */
void Filter_Process(FilterState_t *state, int16_t raw_x, int16_t raw_y,
                    FilterOutput_t *output);

/**
 * @brief  Reset filter state for a specific axis (call on mode change)
 * @param  axis  Pointer to axis filter state
 */
void Filter_ResetAxis(AxisFilter_t *axis);

/**
 * @brief  Update sensitivity scale at runtime (for speed adjustment feature)
 * @note   Changes take effect immediately on next Filter_Process call
 */
void Filter_SetSensitivity(float scale);

/**
 * @brief  Update dead zone threshold at runtime
 */
void Filter_SetDeadZone(int16_t threshold);

#ifdef __cplusplus
}
#endif

#endif /* SIGNAL_FILTER_H */
