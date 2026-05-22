#ifndef __SERVO_H
#define __SERVO_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include "app_config.h"

void Servo_Init(void);
void Servo_SetYawAngle(float angle);
void Servo_SetYawRelativeAngle(float rel_angle);
float Servo_GetYawRelativeAngle(void);
void Servo_SetPitchAngle(float angle);
void Servo_SetCenter(void);
float Servo_Limit(float angle);

#ifdef __cplusplus
}
#endif

#endif
