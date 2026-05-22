#include "aim.h"
#include "servo.h"
#include "k210.h"
#include "mpu6050.h"

float aim_ex_filtered = 0.0f;
float aim_ey_filtered = 0.0f;
uint8_t aim_locked = 0U;
uint8_t aim_lock_count = 0U;
uint32_t aim_last_seen_ms = 0U;
AimMode_t aim_mode = AIM_SEARCH;

static float aim_yaw_angle = 0.0f;
static float aim_pitch_angle = SERVO_CENTER_ANGLE;
static int8_t aim_search_dir = 1;
static uint8_t aim_filter_ready = 0U;
static float gyro_comp_yaw_offset = 0.0f;
static float gyro_comp_pitch_offset = 0.0f;
static uint32_t gyro_comp_last_ms = 0U;
static uint32_t aim_last_update_ms = 0U;

static float Aim_AbsFloat(float value)
{
  return (value < 0.0f) ? -value : value;
}

static float Aim_LimitFloat(float value, float min_value, float max_value)
{
  if (value < min_value)
  {
    return min_value;
  }

  if (value > max_value)
  {
    return max_value;
  }

  return value;
}

static float Aim_LimitStep(float step)
{
  if (step > AIM_MAX_STEP_PER_UPDATE)
  {
    return AIM_MAX_STEP_PER_UPDATE;
  }

  if (step < -AIM_MAX_STEP_PER_UPDATE)
  {
    return -AIM_MAX_STEP_PER_UPDATE;
  }

  return step;
}

static void Aim_SetSearchMode(void)
{
  aim_mode = AIM_SEARCH;
  aim_locked = 0U;
  aim_lock_count = 0U;
  aim_filter_ready = 0U;
  aim_pitch_angle = SEARCH_PITCH_DEFAULT_ANGLE;
  GyroComp_Reset();
}

static void Aim_ApplyServoAngles(uint8_t use_gyro_comp)
{
  float output_yaw;
  float output_pitch;

  aim_yaw_angle = Aim_LimitFloat(aim_yaw_angle, SERVO_YAW_MIN_REL_ANGLE, SERVO_YAW_MAX_REL_ANGLE);
  aim_pitch_angle = Aim_LimitFloat(aim_pitch_angle, SERVO_PITCH_MIN_ANGLE, SERVO_PITCH_MAX_ANGLE);

  output_yaw = aim_yaw_angle;
  output_pitch = aim_pitch_angle;

#if GYRO_COMP_ENABLE
  if (use_gyro_comp != 0U)
  {
    output_yaw += GyroComp_GetYawOffset();
    output_pitch += GyroComp_GetPitchOffset();
  }
#else
  (void)use_gyro_comp;
#endif

  output_yaw = Aim_LimitFloat(output_yaw, SERVO_YAW_MIN_REL_ANGLE, SERVO_YAW_MAX_REL_ANGLE);
  output_pitch = Aim_LimitFloat(output_pitch, SERVO_PITCH_MIN_ANGLE, SERVO_PITCH_MAX_ANGLE);

  Servo_SetYawRelativeAngle(output_yaw);
  Servo_SetPitchAngle(output_pitch);
}

void Aim_Init(void)
{
  Aim_Reset();
  Servo_SetYawRelativeAngle(aim_yaw_angle);
  Servo_SetPitchAngle(aim_pitch_angle);
}

void Aim_Reset(void)
{
  aim_yaw_angle = 0.0f;
  aim_pitch_angle = SEARCH_PITCH_DEFAULT_ANGLE;
  aim_ex_filtered = 0.0f;
  aim_ey_filtered = 0.0f;
  aim_locked = 0U;
  aim_lock_count = 0U;
  aim_last_seen_ms = HAL_GetTick();
  aim_last_update_ms = HAL_GetTick();
  aim_search_dir = 1;
  aim_filter_ready = 0U;
  aim_mode = AIM_SEARCH;
  GyroComp_Reset();
}

void Aim_Update(void)
{
  float yaw_step;
  float pitch_step;
  uint32_t now_ms = HAL_GetTick();

  if ((K210_IsLost() != 0U) || (k210_found == 0U))
  {
    if (k210_new_data != 0U)
    {
      K210_ClearNewDataFlag();
    }
    Aim_SetSearchMode();
    Aim_SearchUpdate();
    return;
  }

  if (k210_new_data == 0U)
  {
    aim_mode = (aim_locked != 0U) ? AIM_LOCKED : AIM_TRACK;
    return;
  }

  aim_last_seen_ms = now_ms;

  if (aim_filter_ready == 0U)
  {
    aim_ex_filtered = (float)k210_ex;
    aim_ey_filtered = (float)k210_ey;
    aim_filter_ready = 1U;
  }
  else
  {
    aim_ex_filtered += AIM_FILTER_ALPHA * ((float)k210_ex - aim_ex_filtered);
    aim_ey_filtered += AIM_FILTER_ALPHA * ((float)k210_ey - aim_ey_filtered);
  }

  K210_ClearNewDataFlag();

  if ((Aim_AbsFloat(aim_ex_filtered) < (float)AIM_DEADZONE_X) &&
      (Aim_AbsFloat(aim_ey_filtered) < (float)AIM_DEADZONE_Y))
  {
    if (aim_lock_count < AIM_LOCK_COUNT_REQUIRED)
    {
      aim_lock_count++;
    }

    if (aim_lock_count >= AIM_LOCK_COUNT_REQUIRED)
    {
      aim_locked = 1U;
      aim_mode = AIM_LOCKED;
    }
    else
    {
      aim_mode = AIM_TRACK;
    }

    GyroComp_Update((float)(now_ms - gyro_comp_last_ms));
    gyro_comp_last_ms = now_ms;
    Aim_ApplyServoAngles(1U);
    return;
  }

  aim_mode = AIM_TRACK;
  aim_locked = 0U;
  aim_lock_count = 0U;

  yaw_step = Aim_LimitStep(AIM_KP_X * aim_ex_filtered);
  pitch_step = Aim_LimitStep(AIM_KP_Y * aim_ey_filtered);

  aim_yaw_angle += yaw_step;
  aim_pitch_angle += pitch_step;

  GyroComp_Update((float)(now_ms - gyro_comp_last_ms));
  gyro_comp_last_ms = now_ms;
  Aim_ApplyServoAngles(1U);
}

void Aim_SearchUpdate(void)
{
  uint32_t now_ms = HAL_GetTick();
  float dt_s = (float)(now_ms - aim_last_update_ms) / 1000.0f;
  float step;

  if (dt_s <= 0.0f)
  {
    dt_s = 0.001f;
  }

  aim_last_update_ms = now_ms;
  aim_pitch_angle = SEARCH_PITCH_DEFAULT_ANGLE;
  step = SEARCH_YAW_SPEED_DPS * dt_s;

  if (step > AIM_MAX_STEP_PER_UPDATE)
  {
    step = AIM_MAX_STEP_PER_UPDATE;
  }

  aim_yaw_angle += ((float)aim_search_dir * step);

  if (aim_yaw_angle >= SEARCH_YAW_RANGE)
  {
    aim_yaw_angle = SEARCH_YAW_RANGE;
    aim_search_dir = -1;
  }
  else if (aim_yaw_angle <= -SEARCH_YAW_RANGE)
  {
    aim_yaw_angle = -SEARCH_YAW_RANGE;
    aim_search_dir = 1;
  }

  Aim_ApplyServoAngles(0U);
}

void GyroComp_Update(float dt_ms)
{
  float dt_s;
  float yaw_delta;
  float pitch_delta;

  if (dt_ms <= 0.0f)
  {
    dt_ms = 1.0f;
  }

  dt_s = dt_ms / 1000.0f;

  gyro_comp_yaw_offset *= GYRO_COMP_DECAY;
  gyro_comp_pitch_offset *= GYRO_COMP_DECAY;

  yaw_delta = gyro_z * GYRO_YAW_GAIN * dt_s;
  pitch_delta = gyro_x * GYRO_PITCH_GAIN * dt_s;

  gyro_comp_yaw_offset += yaw_delta;
  gyro_comp_pitch_offset += pitch_delta;

  gyro_comp_yaw_offset = Aim_LimitFloat(gyro_comp_yaw_offset, -GYRO_COMP_MAX_ANGLE, GYRO_COMP_MAX_ANGLE);
  gyro_comp_pitch_offset = Aim_LimitFloat(gyro_comp_pitch_offset, -GYRO_COMP_MAX_ANGLE, GYRO_COMP_MAX_ANGLE);
}

float GyroComp_GetYawOffset(void)
{
  return gyro_comp_yaw_offset;
}

float GyroComp_GetPitchOffset(void)
{
  return gyro_comp_pitch_offset;
}

void GyroComp_Reset(void)
{
  gyro_comp_yaw_offset = 0.0f;
  gyro_comp_pitch_offset = 0.0f;
  gyro_comp_last_ms = HAL_GetTick();
}

uint8_t Aim_IsLocked(void)
{
  return aim_locked;
}

AimMode_t Aim_GetMode(void)
{
  return aim_mode;
}

float Aim_GetYawAngle(void)
{
  return aim_yaw_angle;
}

float Aim_GetPitchAngle(void)
{
  return aim_pitch_angle;
}
