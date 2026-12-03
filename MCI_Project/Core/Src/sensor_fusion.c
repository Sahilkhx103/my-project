
#include "sensor_fusion.h"
#include "accelerometer.h"
#include "gyroscope.h"

static float current_angle = 0.0f;

void SensorFusion_Calibrate(void) {

    float gyro_sum = 0.0f;
    float acc_angle_sum = 0.0f;
    uint32_t num_samples = 0;

    // Blue LED ON: calibration in progress
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_8, GPIO_PIN_SET);

    uint32_t start_time = HAL_GetTick();

    // Collect sensor readings for 2 seconds
    while ((HAL_GetTick() - start_time) < 2000U) {

        acc_angle_sum += Accel_ReadRawAngle();
        gyro_sum += Gyro_ReadRawRateY();

        num_samples++;

        HAL_Delay(5);
    }

    // Calculate average sensor offsets
    Accel_SetOffset(acc_angle_sum / (float)num_samples);
    Gyro_SetOffset(gyro_sum / (float)num_samples);

    // Initialize the complementary filter
    current_angle = 0.0f;

    // Blue LED OFF: calibration complete
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_8, GPIO_PIN_RESET);
}

float SensorFusion_Update(float acc_angle,
                          float gyro_rate_y,
                          float dt) {

    current_angle = 0.98f *
                    (current_angle + gyro_rate_y * dt)
                    + 0.02f * acc_angle;

    return current_angle;
}

void SensorFusion_Reset(void) {
    current_angle = 0.0f;
}
