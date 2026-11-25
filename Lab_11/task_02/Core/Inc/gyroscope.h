#ifndef GYROSCOPE_H
#define GYROSCOPE_H

#include "main.h"

void Gyro_Init(void);
float Gyro_ReadRawRateY(void);
void Gyro_SetOffset(float offset);
float Gyro_GetRateY(void);

#endif /* GYROSCOPE_H */