#ifndef ACCELEROMETER_H
#define ACCELEROMETER_H

#include "main.h"

void Accel_Init(void);
float Accel_ReadRawAngle(void);
void Accel_SetOffset(float offset);
float Accel_GetAngle(void);

#endif /* ACCELEROMETER_H */