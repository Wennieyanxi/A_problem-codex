#include "servo.h"

extern TIM_HandleTypeDef htim1;
extern TIM_HandleTypeDef htim2;

static float servo_yaw_relative_angle = 0.0f;

static float Servo_LimitRange(float angle, float min_angle, float max_angle)
{
  if (angle < min_angle)
  {
    return min_angle;
  }

  if (angle > max_angle)
  {
    return max_angle;
  }

  return angle;
}

static uint16_t Servo_AngleToPulse(float angle)
{
  float pulse = (float)SERVO_MIN_US;

  pulse += angle * (float)(SERVO_MAX_US - SERVO_MIN_US) / 180.0f;

  return (uint16_t)(pulse + 0.5f);
}

static uint16_t Servo_YawPhysicalAngleToPulse(float physical_angle)
{
  float pulse = (float)SERVO_YAW_MIN_US;

  physical_angle = Servo_LimitRange(physical_angle, 0.0f, 360.0f);
  pulse += physical_angle * (float)(SERVO_YAW_MAX_US - SERVO_YAW_MIN_US) / 360.0f;

  return (uint16_t)(pulse + 0.5f);
}

float Servo_Limit(float angle)
{
  return Servo_LimitRange(angle, SERVO_YAW_MIN_ANGLE, SERVO_YAW_MAX_ANGLE);
}

void Servo_SetYawAngle(float angle)
{
#if SERVO_YAW_IS_360_POSITION_SERVO
  Servo_SetYawRelativeAngle(angle - SERVO_CENTER_ANGLE);
#else
  float limited_angle = Servo_LimitRange(angle, SERVO_YAW_MIN_ANGLE, SERVO_YAW_MAX_ANGLE);
  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, Servo_AngleToPulse(limited_angle));
#endif
}

void Servo_SetYawRelativeAngle(float rel_angle)
{
  float limited_rel_angle;
  float physical_angle;

  limited_rel_angle = Servo_LimitRange(rel_angle, SERVO_YAW_MIN_REL_ANGLE, SERVO_YAW_MAX_REL_ANGLE);

  if ((servo_yaw_relative_angle > 90.0f) && (limited_rel_angle < -90.0f))
  {
    limited_rel_angle = SERVO_YAW_MAX_REL_ANGLE;
  }
  else if ((servo_yaw_relative_angle < -90.0f) && (limited_rel_angle > 90.0f))
  {
    limited_rel_angle = SERVO_YAW_MIN_REL_ANGLE;
  }

  physical_angle = SERVO_YAW_CENTER_PHYSICAL_ANGLE + limited_rel_angle;
  physical_angle = Servo_LimitRange(physical_angle, 0.0f, 360.0f);
  servo_yaw_relative_angle = limited_rel_angle;

  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, Servo_YawPhysicalAngleToPulse(physical_angle));
}

float Servo_GetYawRelativeAngle(void)
{
  return servo_yaw_relative_angle;
}

void Servo_SetPitchAngle(float angle)
{
  float limited_angle = Servo_LimitRange(angle, SERVO_PITCH_MIN_ANGLE, SERVO_PITCH_MAX_ANGLE);
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, Servo_AngleToPulse(limited_angle));
}

void Servo_SetCenter(void)
{
#if SERVO_YAW_IS_360_POSITION_SERVO
  Servo_SetYawRelativeAngle(0.0f);
#else
  Servo_SetYawAngle(SERVO_CENTER_ANGLE);
#endif
  Servo_SetPitchAngle(SERVO_CENTER_ANGLE);
}

void Servo_Init(void)
{
  Servo_SetCenter();
  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
}
