#ifndef ACCELEROMETER_H
#define ACCELEROMETER_H

#include "main.h"

uint8_t Accel_Init(void);
float Accel_ReadRawAngle(void);
void Accel_SetOffset(float offset);
float Accel_GetAngle(void);
float Accel_GetMagnitudeRaw(void);

#endif /* ACCELEROMETER_H */