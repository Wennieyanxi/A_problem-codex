#include "mpu6050.h"

extern I2C_HandleTypeDef hi2c2;

volatile uint8_t mpu6050_ok = 0U;
volatile float gyro_x = 0.0f;
volatile float gyro_y = 0.0f;
volatile float gyro_z = 0.0f;
volatile float acc_x = 0.0f;
volatile float acc_y = 0.0f;
volatile float acc_z = 0.0f;

static float gyro_offset_x = 0.0f;
static float gyro_offset_y = 0.0f;
static float gyro_offset_z = 0.0f;
static uint8_t filter_ready = 0U;

static float MPU6050_AbsFloat(float value)
{
  return (value < 0.0f) ? -value : value;
}

static int16_t MPU6050_ToInt16(uint8_t high, uint8_t low)
{
  return (int16_t)(((uint16_t)high << 8) | low);
}

static uint8_t MPU6050_WriteReg(uint8_t reg, uint8_t value)
{
  return (HAL_I2C_Mem_Write(&hi2c2,
                            MPU6050_ADDR,
                            reg,
                            I2C_MEMADD_SIZE_8BIT,
                            &value,
                            1U,
                            MPU6050_I2C_TIMEOUT_MS) == HAL_OK) ? 1U : 0U;
}

static uint8_t MPU6050_ReadReg(uint8_t reg, uint8_t *value)
{
  return (HAL_I2C_Mem_Read(&hi2c2,
                           MPU6050_ADDR,
                           reg,
                           I2C_MEMADD_SIZE_8BIT,
                           value,
                           1U,
                           MPU6050_I2C_TIMEOUT_MS) == HAL_OK) ? 1U : 0U;
}

static float MPU6050_LowPass(float previous, float input)
{
  return previous + MPU6050_FILTER_ALPHA * (input - previous);
}

uint8_t MPU6050_Init(void)
{
  uint8_t who_am_i = 0U;

  mpu6050_ok = 0U;
  filter_ready = 0U;

  if (MPU6050_ReadReg(MPU6050_REG_WHO_AM_I, &who_am_i) == 0U)
  {
    return 0U;
  }

  if (who_am_i != MPU6050_WHO_AM_I_EXPECTED)
  {
    return 0U;
  }

  if (MPU6050_WriteReg(MPU6050_REG_PWR_MGMT_1, 0x00U) == 0U)
  {
    return 0U;
  }
  HAL_Delay(10);

  if (MPU6050_WriteReg(MPU6050_REG_SMPLRT_DIV, MPU6050_SMPLRT_DIV_VALUE) == 0U)
  {
    return 0U;
  }

  if (MPU6050_WriteReg(MPU6050_REG_CONFIG, MPU6050_DLPF_CONFIG_VALUE) == 0U)
  {
    return 0U;
  }

  if (MPU6050_WriteReg(MPU6050_REG_GYRO_CONFIG, MPU6050_GYRO_CONFIG_VALUE) == 0U)
  {
    return 0U;
  }

  if (MPU6050_WriteReg(MPU6050_REG_ACCEL_CONFIG, MPU6050_ACCEL_CONFIG_VALUE) == 0U)
  {
    return 0U;
  }

  mpu6050_ok = 1U;
  return 1U;
}

uint8_t MPU6050_ReadRaw(MPU6050_RawData_t *raw)
{
  uint8_t data[14];

  if (raw == 0)
  {
    return 0U;
  }

  if (HAL_I2C_Mem_Read(&hi2c2,
                       MPU6050_ADDR,
                       MPU6050_REG_ACCEL_XOUT_H,
                       I2C_MEMADD_SIZE_8BIT,
                       data,
                       sizeof(data),
                       MPU6050_I2C_TIMEOUT_MS) != HAL_OK)
  {
    mpu6050_ok = 0U;
    return 0U;
  }

  raw->acc_x = MPU6050_ToInt16(data[0], data[1]);
  raw->acc_y = MPU6050_ToInt16(data[2], data[3]);
  raw->acc_z = MPU6050_ToInt16(data[4], data[5]);
  raw->gyro_x = MPU6050_ToInt16(data[8], data[9]);
  raw->gyro_y = MPU6050_ToInt16(data[10], data[11]);
  raw->gyro_z = MPU6050_ToInt16(data[12], data[13]);

  mpu6050_ok = 1U;
  return 1U;
}

uint8_t MPU6050_ReadScaled(MPU6050_ScaledData_t *data)
{
  MPU6050_RawData_t raw;
  MPU6050_ScaledData_t current;

  if (data == 0)
  {
    return 0U;
  }

  if (MPU6050_ReadRaw(&raw) == 0U)
  {
    return 0U;
  }

  current.acc_x = (float)raw.acc_x / MPU6050_ACCEL_SCALE;
  current.acc_y = (float)raw.acc_y / MPU6050_ACCEL_SCALE;
  current.acc_z = (float)raw.acc_z / MPU6050_ACCEL_SCALE;
  current.gyro_x = ((float)raw.gyro_x - gyro_offset_x) / MPU6050_GYRO_SCALE;
  current.gyro_y = ((float)raw.gyro_y - gyro_offset_y) / MPU6050_GYRO_SCALE;
  current.gyro_z = ((float)raw.gyro_z - gyro_offset_z) / MPU6050_GYRO_SCALE;

  if (filter_ready == 0U)
  {
    acc_x = current.acc_x;
    acc_y = current.acc_y;
    acc_z = current.acc_z;
    gyro_x = current.gyro_x;
    gyro_y = current.gyro_y;
    gyro_z = current.gyro_z;
    filter_ready = 1U;
  }
  else
  {
    acc_x = MPU6050_LowPass(acc_x, current.acc_x);
    acc_y = MPU6050_LowPass(acc_y, current.acc_y);
    acc_z = MPU6050_LowPass(acc_z, current.acc_z);
    gyro_x = MPU6050_LowPass(gyro_x, current.gyro_x);
    gyro_y = MPU6050_LowPass(gyro_y, current.gyro_y);
    gyro_z = MPU6050_LowPass(gyro_z, current.gyro_z);
  }

  data->acc_x = acc_x;
  data->acc_y = acc_y;
  data->acc_z = acc_z;
  data->gyro_x = gyro_x;
  data->gyro_y = gyro_y;
  data->gyro_z = gyro_z;

  return 1U;
}

uint8_t MPU6050_ReadGyro(float *gx, float *gy, float *gz)
{
  MPU6050_ScaledData_t data;

  if ((gx == 0) || (gy == 0) || (gz == 0))
  {
    return 0U;
  }

  if (MPU6050_ReadScaled(&data) == 0U)
  {
    return 0U;
  }

  *gx = data.gyro_x;
  *gy = data.gyro_y;
  *gz = data.gyro_z;
  return 1U;
}

uint8_t MPU6050_ReadAccel(float *ax, float *ay, float *az)
{
  MPU6050_ScaledData_t data;

  if ((ax == 0) || (ay == 0) || (az == 0))
  {
    return 0U;
  }

  if (MPU6050_ReadScaled(&data) == 0U)
  {
    return 0U;
  }

  *ax = data.acc_x;
  *ay = data.acc_y;
  *az = data.acc_z;
  return 1U;
}

void MPU6050_Calibrate(uint16_t samples)
{
  uint32_t i;
  uint16_t valid_samples = 0U;
  int32_t sum_x = 0;
  int32_t sum_y = 0;
  int32_t sum_z = 0;
  MPU6050_RawData_t raw;

  if (samples == 0U)
  {
    samples = MPU6050_CALIB_SAMPLES;
  }

  for (i = 0U; i < samples; i++)
  {
    if (MPU6050_ReadRaw(&raw) != 0U)
    {
      sum_x += raw.gyro_x;
      sum_y += raw.gyro_y;
      sum_z += raw.gyro_z;
      valid_samples++;
    }
    HAL_Delay(2);
  }

  if (valid_samples > 0U)
  {
    gyro_offset_x = (float)sum_x / (float)valid_samples;
    gyro_offset_y = (float)sum_y / (float)valid_samples;
    gyro_offset_z = (float)sum_z / (float)valid_samples;
    filter_ready = 0U;
  }
}

uint8_t MPU6050_IsShaking(void)
{
#if GYRO_STABLE_CHECK_ENABLE
  if ((MPU6050_AbsFloat(gyro_x) > GYRO_SHAKE_THRESHOLD) ||
      (MPU6050_AbsFloat(gyro_y) > GYRO_SHAKE_THRESHOLD) ||
      (MPU6050_AbsFloat(gyro_z) > GYRO_SHAKE_THRESHOLD))
  {
    return 1U;
  }
#endif
  return 0U;
}

void Gyro_Compensate(void)
{
}

