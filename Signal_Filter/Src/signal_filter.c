/**
 ******************************************************************************
 * @file    signal_filter.c
 * @brief   Signal Processing Implementation for Accelerometer Data Smoothing
 *
 * @author  Your Name
 * @date    2024
 ******************************************************************************
 */

#include "signal_filter.h"
#include <string.h>
#include <stdlib.h>

/* ============================================================================
 * PRIVATE VARIABLES (runtime-adjustable parameters)
 * ============================================================================ */

static float   _sensitivity  = FILTER_SENSITIVITY_SCALE;
static int16_t _dead_zone    = FILTER_DEAD_ZONE_THRESHOLD;

/* ============================================================================
 * PRIVATE FUNCTIONS
 * ============================================================================ */

/**
 * @brief Moving Average Filter
 *        Maintains a circular buffer and running sum for O(1) computation
 */
static int16_t MovingAverage_Process(AxisFilter_t *axis, int16_t input)
{
    /* Remove oldest sample from running sum */
    axis->ma_sum -= axis->ma_buffer[axis->ma_index];

    /* Add new sample */
    axis->ma_buffer[axis->ma_index] = input;
    axis->ma_sum += input;

    /* Advance circular buffer index */
    axis->ma_index = (axis->ma_index + 1) % FILTER_MA_WINDOW_SIZE;

    /* Return average (divide by window size) */
    return (int16_t)(axis->ma_sum / FILTER_MA_WINDOW_SIZE);
}

/**
 * @brief Dead Zone Check
 *        Returns 0 if value is within ±threshold, otherwise passes through
 *        This eliminates the idle drift/noise when board is stationary
 */
static int16_t DeadZone_Apply(int16_t value, int16_t threshold)
{
    if (value > threshold)
        return value - threshold;  /* Subtract threshold offset */
    else if (value < -threshold)
        return value + threshold;  /* Add back threshold offset */
    else
        return 0;                  /* In dead zone: output zero */
}

/**
 * @brief IIR Low-Pass Filter (single-pole, first order)
 *        y[n] = alpha * x[n] + (1 - alpha) * y[n-1]
 *        alpha = FILTER_LPF_ALPHA (0.3 = fairly smooth, not too laggy)
 */
static float LowPassFilter_Process(AxisFilter_t *axis, float input)
{
    axis->lpf_output = (FILTER_LPF_ALPHA * input) +
                       ((1.0f - FILTER_LPF_ALPHA) * axis->lpf_output);
    return axis->lpf_output;
}

/**
 * @brief Clamp value to [-max, +max] range
 */
static int8_t Clamp_Int8(float value, int8_t max_val)
{
    if      (value >  max_val)  return  max_val;
    else if (value < -max_val)  return -max_val;
    else                        return  (int8_t)value;
}

/* ============================================================================
 * PUBLIC API IMPLEMENTATION
 * ============================================================================ */

void Filter_Init(FilterState_t *state)
{
    memset(state, 0, sizeof(FilterState_t));
    _sensitivity = FILTER_SENSITIVITY_SCALE;
    _dead_zone   = FILTER_DEAD_ZONE_THRESHOLD;
}

int8_t Filter_ProcessAxis(AxisFilter_t *axis, int16_t raw)
{
    /* Stage 1: Moving average (reduces high-frequency noise) */
    int16_t averaged = MovingAverage_Process(axis, raw);

    /* Stage 2: Dead zone (eliminates idle drift) */
    int16_t after_dz = DeadZone_Apply(averaged, _dead_zone);

    /* Stage 3: IIR Low-pass filter (smooths cursor movement) */
    float smoothed = LowPassFilter_Process(axis, (float)after_dz);

    /* Stage 4: Scale to pixel delta and clamp */
    float scaled = smoothed * (_sensitivity / 1000.0f);
    int8_t output = Clamp_Int8(scaled, FILTER_OUTPUT_CLAMP);

    axis->output_last = output;
    return output;
}

void Filter_Process(FilterState_t *state, int16_t raw_x, int16_t raw_y,
                    FilterOutput_t *output)
{
    /* X-axis controls horizontal cursor movement */
    output->dx = Filter_ProcessAxis(&state->x, raw_x);

    /* Y-axis controls vertical cursor movement (inverted: tilt forward = up) */
    output->dy = -Filter_ProcessAxis(&state->y, raw_y);
}

void Filter_ResetAxis(AxisFilter_t *axis)
{
    memset(axis, 0, sizeof(AxisFilter_t));
}

void Filter_SetSensitivity(float scale)
{
    if (scale > 0.0f)
        _sensitivity = scale;
}

void Filter_SetDeadZone(int16_t threshold)
{
    if (threshold >= 0)
        _dead_zone = threshold;
}
