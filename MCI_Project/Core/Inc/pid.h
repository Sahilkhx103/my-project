#ifndef PID_H
#define PID_H

typedef struct {
    float Kp;
    float Ki;
    float Kd;
    float setpoint;
    float integral;
    float prev_error;
    float integral_limit;
    float output_limit;
    float rate_lpf;
} PID_Controller;

void PID_Init(PID_Controller *pid, float kp, float ki, float kd, float setpoint, float integral_limit, float output_limit);
void PID_Reset(PID_Controller *pid);
float PID_Compute(PID_Controller *pid, float measurement,
                  float gyro_rate, float dt);

#endif /* PID_H */