#include "gyroscope.h"

extern SPI_HandleTypeDef hspi1;

static float gyro_y_offset = 0.0f;

void Gyro_Init(void) {
    // uint8_t gyro_init_tx[2] = {0x20, 0x0F};
    uint8_t gyro_init_tx[2] = {0x20, 0xCF};  // 760 Hz ODR, 30 Hz cutoff, XYZ on //replaced

    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_3, GPIO_PIN_RESET);
    HAL_SPI_Transmit(&hspi1, gyro_init_tx, 2, 100);
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_3, GPIO_PIN_SET);
}

float Gyro_ReadRawRateY(void) {
    uint8_t gyro_tx[3] = {0xEA, 0x00, 0x00};
    uint8_t gyro_rx[3] = {0};

    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_3, GPIO_PIN_RESET);
    HAL_SPI_TransmitReceive(&hspi1, gyro_tx, gyro_rx, 3, 100);
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_3, GPIO_PIN_SET);

    int16_t raw_gyro_y = (int16_t)((gyro_rx[2] << 8) | gyro_rx[1]);

    return -(float)raw_gyro_y * 0.00875f;
}

void Gyro_SetOffset(float offset) {
    gyro_y_offset = offset;
}

float Gyro_GetRateY(void) {
    return Gyro_ReadRawRateY() - gyro_y_offset;
}