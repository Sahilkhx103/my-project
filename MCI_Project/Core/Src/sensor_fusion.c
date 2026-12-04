
#include "sensor_fusion.h"
#include "accelerometer.h"
#include "gyroscope.h"
#include <math.h>

#define FILTER_ALPHA 0.985f
#define ACC_G_TOL    0.25f

static float current_angle = 0.0f;
static float acc_reference = 0.0f;

// Debugger variables
volatile float shared_acc_g_ratio = 0.0f;
volatile uint8_t shared_acc_rejected = 0;
volatile uint32_t acc_rejection_count = 0;
volatile float acc_min_g = 1.0f;
volatile float acc_max_g = 1.0f;
volatile uint8_t calibration_ok = 0;
volatile uint32_t calibration_valid_samples = 0;
volatile uint32_t calibration_invalid_samples = 0;


uint8_t SensorFusion_Calibrate(void) {

    float gyro_sum = 0.0f;
    float acc_angle_sum = 0.0f;
    float acc_magnitude_sum = 0.0f;

    calibration_ok = 0;
    calibration_valid_samples = 0;
    calibration_invalid_samples = 0;

    acc_reference = 0.0f;

    // Blue LED ON during calibration
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_8, GPIO_PIN_SET);

    uint32_t start_time = HAL_GetTick();

    while ((HAL_GetTick() - start_time) < 2000U) {

        float angle = Accel_ReadRawAngle();
        float magnitude = Accel_GetMagnitudeRaw();
        float rate = Gyro_ReadRawRateY();

        if (isfinite(angle) &&
            isfinite(magnitude) &&
            isfinite(rate) &&
            magnitude > 0.0f) {

            acc_angle_sum += angle;
            acc_magnitude_sum += magnitude;
            gyro_sum += rate;

            calibration_valid_samples++;

        } else {

            calibration_invalid_samples++;
        }

        HAL_Delay(5);
    }

    // Require sufficient samples and no invalid readings
    if (calibration_valid_samples >= 100U &&
        calibration_invalid_samples == 0U) {

        float n = (float)calibration_valid_samples;

        Accel_SetOffset(acc_angle_sum / n);
        Gyro_SetOffset(gyro_sum / n);

        acc_reference = acc_magnitude_sum / n;

        if (isfinite(acc_reference) &&
            acc_reference > 0.0f) {

            calibration_ok = 1;
        }
    }

    current_angle = 0.0f;

    shared_acc_g_ratio = 0.0f;
    shared_acc_rejected = 0;

    // Blue LED OFF
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_8, GPIO_PIN_RESET);

    return calibration_ok;
}

float SensorFusion_Update(float acc_angle,
                          float gyro_rate_y,
                          float dt) {

    float magnitude = Accel_GetMagnitudeRaw();

    // Invalid sensor data or failed calibration
    if (!isfinite(acc_angle) ||
        !isfinite(gyro_rate_y) ||
        !isfinite(magnitude) ||
        !isfinite(acc_reference) ||
        acc_reference <= 0.0f) {

        shared_acc_rejected = 1;
        shared_acc_g_ratio = NAN;

        // Existing fall protection will stop motors
        return NAN;
    }

    // Gyroscope prediction
    float predicted =
        current_angle + gyro_rate_y * dt;

    // Acceleration relative to stationary gravity
    float g_ratio = magnitude / acc_reference;

    shared_acc_g_ratio = g_ratio;
    if (g_ratio < acc_min_g) {
    acc_min_g = g_ratio;
}

if (g_ratio > acc_max_g) {
    acc_max_g = g_ratio;
}

    // Reject accelerometer during abnormal acceleration
    if (fabsf(g_ratio - 1.0f) > ACC_G_TOL) {

        current_angle = predicted;

        shared_acc_rejected = 1;

        acc_rejection_count++;

    } else {

        current_angle =
            FILTER_ALPHA * predicted +
            (1.0f - FILTER_ALPHA) * acc_angle;

        shared_acc_rejected = 0;
    }

    return current_angle;
}


void SensorFusion_Reset(void) {
    current_angle = 0.0f;
}
