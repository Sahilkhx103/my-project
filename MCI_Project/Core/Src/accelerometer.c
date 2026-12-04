#include "accelerometer.h"
#include <math.h>

extern I2C_HandleTypeDef hi2c1;

static float acc_angle_offset = 0.0f;
static float acc_magnitude_raw = 0.0f;
volatile uint32_t acc_read_errors = 0;
volatile uint8_t acc_last_status = 0;
volatile uint8_t acc_init_status = 0;
volatile uint8_t acc_ctrl_reg1 = 0;
volatile uint8_t acc_init_ok = 0;


uint8_t Accel_Init(void) {

    uint8_t accel_init_data[2] = {0x20, 0x77};

    acc_init_ok = 0;

    HAL_StatusTypeDef status =
        HAL_I2C_Master_Transmit(
            &hi2c1,
            (uint16_t)(0x19 << 1),
            accel_init_data,
            2, 100);

    acc_init_status = (uint8_t)status;

    if (status != HAL_OK) {
        return 0;
    }

    // Read back accelerometer configuration
    uint8_t reg_value = 0;

    status = HAL_I2C_Mem_Read(
        &hi2c1,
        (uint16_t)(0x19 << 1),
        0x20,
        I2C_MEMADD_SIZE_8BIT,
        &reg_value,
        1, 100);

    acc_init_status = (uint8_t)status;
    acc_ctrl_reg1 = reg_value;

    // Verify configuration
    if (status != HAL_OK ||
        acc_ctrl_reg1 != 0x77U) {

        return 0;
    }

    acc_init_ok = 1;

    return 1;
}


float Accel_ReadRawAngle(void) {

    uint8_t accel_rx[6];

    
HAL_StatusTypeDef status =
    HAL_I2C_Mem_Read(&hi2c1,
                     (uint16_t)(0x19 << 1),
                     (0x28 | 0x80),
                     I2C_MEMADD_SIZE_8BIT,
                     accel_rx, 6, 2);
acc_last_status = (uint8_t)status;

if (status != HAL_OK) {

    acc_read_errors++;

    acc_magnitude_raw = NAN;

    return NAN;
}

    int16_t raw_acc_x = (int16_t)(
        (accel_rx[1] << 8) | accel_rx[0]);

    int16_t raw_acc_y = (int16_t)(
        (accel_rx[3] << 8) | accel_rx[2]);

    int16_t raw_acc_z = (int16_t)(
        (accel_rx[5] << 8) | accel_rx[4]);

    float ax = (float)raw_acc_x;
    float ay = (float)raw_acc_y;
    float az = (float)raw_acc_z;

    // Total acceleration magnitude
    acc_magnitude_raw = sqrtf(
        ax * ax + ay * ay + az * az
    );

    // Preserve our verified tilt axis and signs
    return atan2f(ax, -az) *
           (180.0f / 3.14159f);
}

void Accel_SetOffset(float offset) {
    acc_angle_offset = offset;
}

float Accel_GetAngle(void) {
    return Accel_ReadRawAngle() - acc_angle_offset;
}

float Accel_GetMagnitudeRaw(void) {
    return acc_magnitude_raw;
}