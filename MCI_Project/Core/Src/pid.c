
#include "pid.h"

#define PID_D_LPF_ALPHA 0.37f

void PID_Init(PID_Controller *pid, float kp, float ki,
              float kd, float setpoint,
              float integral_limit, float output_limit) {

    pid->Kp = kp;
    pid->Ki = ki;
    pid->Kd = kd;
    pid->setpoint = setpoint;

    pid->integral = 0.0f;
    pid->prev_error = 0.0f;
    pid->rate_lpf = 0.0f;

    pid->integral_limit = integral_limit;
    pid->output_limit = output_limit;
}

void PID_Reset(PID_Controller *pid) {
    pid->integral = 0.0f;
    pid->prev_error = 0.0f;
    pid->rate_lpf = 0.0f;
}

float PID_Compute(PID_Controller *pid, float measurement,
                  float gyro_rate, float dt) {

    float error = measurement - pid->setpoint;

    // Integral term
    pid->integral += error * dt;

    if (pid->integral > pid->integral_limit) {
        pid->integral = pid->integral_limit;
    } else if (pid->integral < -pid->integral_limit) {
        pid->integral = -pid->integral_limit;
    }

    // Low-pass filter on gyroscope rate
    pid->rate_lpf += PID_D_LPF_ALPHA *
                     (gyro_rate - pid->rate_lpf);

    // Derivative directly from gyroscope
    float derivative = pid->rate_lpf;

    pid->prev_error = error;

    // PID output
    float output = (pid->Kp * error)
                 + (pid->Ki * pid->integral)
                 + (pid->Kd * derivative);

    // Output saturation
    if (output > pid->output_limit) {
        output = pid->output_limit;
    } else if (output < -pid->output_limit) {
        output = -pid->output_limit;
    }

    return output;
}