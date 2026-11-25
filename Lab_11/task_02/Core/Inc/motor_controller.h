#ifndef MOTOR_CONTROLLER_H
#define MOTOR_CONTROLLER_H

#include "main.h"

#define MOTOR_MAX_PWM 2399U

void Motor_Init(void);
void right_mf(uint16_t speed);
void right_mr(uint16_t speed);
void left_mf(uint16_t speed);
void left_mr(uint16_t speed);
void motors_stop(void);
void Motor_SetOutput(float control_signal);

#endif /* MOTOR_CONTROLLER_H */