#include "accelerometer.h"
#include <math.h>

extern I2C_HandleTypeDef hi2c1;

static float acc_angle_offset = 0.0f;

void Accel_Init(void) {
    uint8_t accel_init_data[2] = {0x20, 0x77};
    HAL_I2C_Master_Transmit(&hi2c1, (uint16_t)(0x19 << 1), accel_init_data, 2, 100);
}

float Accel_ReadRawAngle(void) {
    uint8_t accel_rx[6];
    HAL_I2C_Mem_Read(&hi2c1, (uint16_t)(0x19 << 1), (0x28 | 0x80), I2C_MEMADD_SIZE_8BIT, accel_rx, 6, 100);

    int16_t raw_acc_x = (int16_t)((accel_rx[1] << 8) | accel_rx[0]);
    int16_t raw_acc_z = (int16_t)((accel_rx[5] << 8) | accel_rx[4]);

    return atan2f((float)raw_acc_x, (float)(-raw_acc_z)) * (180.0f / 3.14159f);
}

void Accel_SetOffset(float offset) {
    acc_angle_offset = offset;
}

float Accel_GetAngle(void) {
    return Accel_ReadRawAngle() - acc_angle_offset;
}