#include "gyroscope.h"
#include <math.h>

extern SPI_HandleTypeDef hspi1;

static float gyro_y_offset = 0.0f;
volatile uint8_t gyro_who_am_i = 0;
volatile uint8_t gyro_ctrl_reg1 = 0;
volatile uint8_t gyro_ctrl_reg4 = 0;
volatile uint8_t gyro_ctrl_reg5 = 0;
volatile uint32_t gyro_read_errors = 0;
volatile uint8_t gyro_last_status = 0;
volatile uint8_t gyro_init_ok = 0;

volatile uint32_t gyro_register_errors = 0;


static uint8_t Gyro_ReadRegister(uint8_t reg) {

    uint8_t tx[2] = {reg | 0x80U, 0x00};
    uint8_t rx[2] = {0};

    // Select gyroscope
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_3,
                      GPIO_PIN_RESET);

    HAL_StatusTypeDef status =
        HAL_SPI_TransmitReceive(&hspi1,
                                tx, rx, 2, 100);

    // Deselect gyroscope
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_3,
                      GPIO_PIN_SET);

    if (status != HAL_OK) {
        gyro_register_errors++;
        return 0xFFU;
    }

    return rx[1];
}


uint8_t Gyro_Init(void) {

    uint8_t gyro_init_tx[2] = {0x20, 0xCF};

    // Write existing gyroscope configuration
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_3,
                      GPIO_PIN_RESET);

    HAL_StatusTypeDef status =
        HAL_SPI_Transmit(&hspi1,
                         gyro_init_tx, 2, 100);

    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_3,
                      GPIO_PIN_SET);

    if (status != HAL_OK) {
        gyro_register_errors++;
    }

// Configure +/-500 degrees/second and enable BDU
uint8_t gyro_range_tx[2] = {0x23, 0x90};

HAL_GPIO_WritePin(GPIOE, GPIO_PIN_3,
                  GPIO_PIN_RESET);

status = HAL_SPI_Transmit(&hspi1,
                          gyro_range_tx, 2, 100);

HAL_GPIO_WritePin(GPIOE, GPIO_PIN_3,
                  GPIO_PIN_SET);

if (status != HAL_OK) {
    gyro_register_errors++;
}

    HAL_Delay(10);

    // Read back actual hardware registers
    gyro_who_am_i  = Gyro_ReadRegister(0x0F);
    gyro_ctrl_reg1 = Gyro_ReadRegister(0x20);
    gyro_ctrl_reg4 = Gyro_ReadRegister(0x23);
    gyro_ctrl_reg5 = Gyro_ReadRegister(0x24);

    // Verify gyroscope initialization
    gyro_init_ok = 0;

    if (gyro_register_errors != 0U ||
        gyro_who_am_i  != 0xD3U ||
        gyro_ctrl_reg1 != 0xCFU ||
        gyro_ctrl_reg4 != 0x90U ||
        gyro_ctrl_reg5 != 0x00U) {

        return 0;
    }

    gyro_init_ok = 1;

    return 1;

}



float Gyro_ReadRawRateY(void) {

    uint8_t gyro_tx[3] = {0xEA, 0x00, 0x00};
    uint8_t gyro_rx[3] = {0};

    // Select gyroscope
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_3,
                      GPIO_PIN_RESET);

    HAL_StatusTypeDef status =
        HAL_SPI_TransmitReceive(&hspi1,
                                gyro_tx,
                                gyro_rx,
                                3, 2);

    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_3,
                      GPIO_PIN_SET);
    gyro_last_status = (uint8_t)status;

    if (status != HAL_OK) {
        gyro_read_errors++;
        return NAN;
    }

    int16_t raw_gyro_y = (int16_t)(
        (gyro_rx[2] << 8) | gyro_rx[1]);

    // Preserve verified direction and sensitivity
    return -(float)raw_gyro_y * 0.0175f;
}

void Gyro_SetOffset(float offset) {
    gyro_y_offset = offset;
}

float Gyro_GetRateY(void) {
    return Gyro_ReadRawRateY() - gyro_y_offset;
}