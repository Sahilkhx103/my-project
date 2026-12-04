#ifndef SENSOR_FUSION_H
#define SENSOR_FUSION_H

#include "main.h"

uint8_t SensorFusion_Calibrate(void);
float SensorFusion_Update(float acc_angle, float gyro_rate_y, float dt);
void SensorFusion_Reset(void);

#endif /* SENSOR_FUSION_H */