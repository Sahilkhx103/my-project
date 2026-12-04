#include "motor_controller.h"
#include <math.h>

extern TIM_HandleTypeDef htim4;
#define MOTOR_MIN_PWM_R_FWD 100U
#define MOTOR_MIN_PWM_L_FWD 185U

#define MOTOR_MIN_PWM_R_BWD 100U
#define MOTOR_MIN_PWM_L_BWD 170U

#define MOTOR_GAIN_R 1.00f
#define MOTOR_GAIN_L 0.95f


// #define MOTOR_START_PWM 160U   // measured 130 no-load, +margin for ground friction

// void Motor_SetOutput(float u) {
//     float mag = fabsf(u);
//     if (mag < 20.0f) { motors_stop(); return; }
//     if (mag > MOTOR_MAX_PWM) mag = MOTOR_MAX_PWM;

//     uint16_t duty = (uint16_t)(MOTOR_START_PWM +
//         mag * (MOTOR_MAX_PWM - MOTOR_START_PWM) / (float)MOTOR_MAX_PWM);

//     if (u > 0) { right_mf(duty); left_mf(duty); }
//     else       { right_mr(duty); left_mr(duty); }
// }

void Motor_Init(void) {
    HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_2);
    motors_stop();
}

void right_mf(uint16_t speed) {
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_0, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_1, GPIO_PIN_RESET);

    __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, speed);
}

void right_mr(uint16_t speed) {
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_0, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_1, GPIO_PIN_SET);

    __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, speed);
}

void left_mf(uint16_t speed) {
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_RESET);

    __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_2, speed);
}

void left_mr(uint16_t speed) {
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_SET);

    __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_2, speed);
}

void motors_stop(void) {
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3, GPIO_PIN_RESET);

    __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, 0);
    __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_2, 0);
}



void Motor_SetOutput(float control_signal) {

    float mag = fabsf(control_signal);

    // Stop motors for invalid or very small commands
    if (!isfinite(control_signal) || mag <= 5.0f) {
        motors_stop();
        return;
    }

    // Limit PID output
    if (mag > MOTOR_MAX_PWM) {
        mag = MOTOR_MAX_PWM;
    }

    uint16_t min_pwm_r;
    uint16_t min_pwm_l;

    // Select direction-specific compensation
    if (control_signal > 0.0f) {

        min_pwm_r = MOTOR_MIN_PWM_R_FWD;
        min_pwm_l = MOTOR_MIN_PWM_L_FWD;

    } else {

        min_pwm_r = MOTOR_MIN_PWM_R_BWD;
        min_pwm_l = MOTOR_MIN_PWM_L_BWD;
    }

    // Calculate compensated PWM with motor scaling
float pwm_r = min_pwm_r +
    MOTOR_GAIN_R * mag *
    (MOTOR_MAX_PWM - min_pwm_r)
    / (float)MOTOR_MAX_PWM;

float pwm_l = min_pwm_l +
    MOTOR_GAIN_L * mag *
    (MOTOR_MAX_PWM - min_pwm_l)
    / (float)MOTOR_MAX_PWM;

if (pwm_r > MOTOR_MAX_PWM) {
    pwm_r = MOTOR_MAX_PWM;
}

if (pwm_l > MOTOR_MAX_PWM) {
    pwm_l = MOTOR_MAX_PWM;
}

uint16_t pwm_right = (uint16_t)pwm_r;
uint16_t pwm_left = (uint16_t)pwm_l;

    // Preserve existing motor directions
    if (control_signal > 0.0f) {

        right_mf(pwm_right);
        left_mf(pwm_left);

    } else {

        right_mr(pwm_right);
        left_mr(pwm_left);
    }
}