#include "trajectory.h"
#include <math.h>

#define TRAJECTORY_PI  3.1415926f

static TrajectoryMode_t trajectory_mode = TRAJECTORY_DEFAULT_MODE;

static float Trajectory_ModProgress(uint32_t elapsed_ms)
{
  uint32_t lap_ms = elapsed_ms % CAR_LAP_TIME_MS;
  return (float)lap_ms / (float)CAR_LAP_TIME_MS;
}

static void Trajectory_Circle(float progress, float *yaw_angle, float *pitch_angle)
{
  float theta = 2.0f * TRAJECTORY_PI * progress;

  *yaw_angle = SERVO_CENTER_ANGLE + CIRCLE_RADIUS_PARAM * cosf(theta);
  *pitch_angle = SERVO_CENTER_ANGLE + CIRCLE_RADIUS_PARAM * sinf(theta);
}

static void Trajectory_Rect(float progress, float *yaw_angle, float *pitch_angle)
{
  float segment = progress * 4.0f;
  float local = segment - (float)((uint32_t)segment);
  float left = SERVO_CENTER_ANGLE - (RECT_WIDTH_PARAM * 0.5f);
  float right = SERVO_CENTER_ANGLE + (RECT_WIDTH_PARAM * 0.5f);
  float top = SERVO_CENTER_ANGLE + (RECT_HEIGHT_PARAM * 0.5f);
  float bottom = SERVO_CENTER_ANGLE - (RECT_HEIGHT_PARAM * 0.5f);

  if (segment < 1.0f)
  {
    *yaw_angle = left + (right - left) * local;
    *pitch_angle = top;
  }
  else if (segment < 2.0f)
  {
    *yaw_angle = right;
    *pitch_angle = top + (bottom - top) * local;
  }
  else if (segment < 3.0f)
  {
    *yaw_angle = right + (left - right) * local;
    *pitch_angle = bottom;
  }
  else
  {
    *yaw_angle = left;
    *pitch_angle = bottom + (top - bottom) * local;
  }
}

void Trajectory_Reset(void)
{
}

void Trajectory_SetMode(TrajectoryMode_t mode)
{
  trajectory_mode = mode;
}

TrajectoryMode_t Trajectory_GetMode(void)
{
  return trajectory_mode;
}

void Trajectory_Update(uint32_t elapsed_ms, float *yaw_angle, float *pitch_angle)
{
  float progress = Trajectory_ModProgress(elapsed_ms);

  if ((yaw_angle == 0) || (pitch_angle == 0))
  {
    return;
  }

  switch (trajectory_mode)
  {
    case MODE_DRAW_CIRCLE:
      Trajectory_Circle(progress, yaw_angle, pitch_angle);
      break;

    case MODE_DRAW_RECT:
      Trajectory_Rect(progress, yaw_angle, pitch_angle);
      break;

    case MODE_AIM_CENTER:
    default:
      *yaw_angle = SERVO_CENTER_ANGLE;
      *pitch_angle = SERVO_CENTER_ANGLE;
      break;
  }
}

