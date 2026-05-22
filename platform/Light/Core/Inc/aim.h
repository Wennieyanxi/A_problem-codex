#ifndef __AIM_H
#define __AIM_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include "app_config.h"
#include <stdint.h>

typedef enum
{
  AIM_SEARCH = 0,
  AIM_TRACK,
  AIM_LOCKED
} AimMode_t;

extern float aim_ex_filtered;
extern float aim_ey_filtered;
extern uint8_t aim_locked;
extern uint8_t aim_lock_count;
extern uint32_t aim_last_seen_ms;
extern AimMode_t aim_mode;

void Aim_Init(void);
void Aim_Reset(void);
void Aim_Update(void);
void Aim_SearchUpdate(void);
void GyroComp_Update(float dt_ms);
float GyroComp_GetYawOffset(void);
float GyroComp_GetPitchOffset(void);
void GyroComp_Reset(void);
uint8_t Aim_IsLocked(void);
AimMode_t Aim_GetMode(void);
float Aim_GetYawAngle(void);
float Aim_GetPitchAngle(void);

#ifdef __cplusplus
}
#endif

#endif
