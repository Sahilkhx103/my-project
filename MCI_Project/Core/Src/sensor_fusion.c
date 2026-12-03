#include "sensor_fusion.h"
#include "accelerometer.h"
#include "gyroscope.h"

static float current_angle = 0.0f;

void SensorFusion_Calibrate(void) {
    const int num_samples = 100;
    float gyro_sum = 0.0f;
    float acc_angle_sum = 0.0f;

    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_8, GPIO_PIN_SET);

    for (int i = 0; i < num_samples; i++) {
        acc_angle_sum += Accel_ReadRawAngle();
        gyro_sum += Gyro_ReadRawRateY();
        // HAL_Delay(5);
    }

    Accel_SetOffset(acc_angle_sum / (float)num_samples);
    Gyro_SetOffset(gyro_sum / (float)num_samples);
    current_angle = 0.0f;

    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_8, GPIO_PIN_RESET);
}

float SensorFusion_Update(float acc_angle, float gyro_rate_y, float dt) {
    current_angle = 0.98f * (current_angle + (gyro_rate_y * dt)) + (0.02f * acc_angle);
    return current_angle;
}

void SensorFusion_Reset(void) {
    current_angle = 0.0f;
}