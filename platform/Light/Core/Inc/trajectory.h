#ifndef __TRAJECTORY_H
#define __TRAJECTORY_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include "app_config.h"
#include <stdint.h>

typedef enum
{
  MODE_AIM_CENTER = 0,
  MODE_DRAW_CIRCLE,
  MODE_DRAW_RECT
} TrajectoryMode_t;

#define TRAJECTORY_DEFAULT_MODE      MODE_AIM_CENTER

void Trajectory_Reset(void);
void Trajectory_SetMode(TrajectoryMode_t mode);
TrajectoryMode_t Trajectory_GetMode(void);
void Trajectory_Update(uint32_t elapsed_ms, float *yaw_angle, float *pitch_angle);

#ifdef __cplusplus
}
#endif

#endif
