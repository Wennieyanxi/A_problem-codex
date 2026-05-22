#ifndef __MPU6050_H
#define __MPU6050_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include "app_config.h"
#include <stdint.h>

#define MPU6050_ADDR                  (0x68U << 1)
#define MPU6050_WHO_AM_I_EXPECTED     0x68U

#define MPU6050_REG_SMPLRT_DIV        0x19U
#define MPU6050_REG_CONFIG            0x1AU
#define MPU6050_REG_GYRO_CONFIG       0x1BU
#define MPU6050_REG_ACCEL_CONFIG      0x1CU
#define MPU6050_REG_ACCEL_XOUT_H      0x3BU
#define MPU6050_REG_GYRO_XOUT_H       0x43U
#define MPU6050_REG_PWR_MGMT_1        0x6BU
#define MPU6050_REG_WHO_AM_I          0x75U

#define MPU6050_GYRO_CONFIG_VALUE     0x00U
#define MPU6050_ACCEL_CONFIG_VALUE    0x00U
#define MPU6050_DLPF_CONFIG_VALUE     0x03U
#define MPU6050_SMPLRT_DIV_VALUE      0x07U

#define MPU6050_GYRO_SCALE            131.0f
#define MPU6050_ACCEL_SCALE           16384.0f
#define MPU6050_I2C_TIMEOUT_MS        10U

typedef struct
{
  int16_t acc_x;
  int16_t acc_y;
  int16_t acc_z;
  int16_t gyro_x;
  int16_t gyro_y;
  int16_t gyro_z;
} MPU6050_RawData_t;

typedef struct
{
  float acc_x;
  float acc_y;
  float acc_z;
  float gyro_x;
  float gyro_y;
  float gyro_z;
} MPU6050_ScaledData_t;

extern volatile uint8_t mpu6050_ok;
extern volatile float gyro_x;
extern volatile float gyro_y;
extern volatile float gyro_z;
extern volatile float acc_x;
extern volatile float acc_y;
extern volatile float acc_z;

uint8_t MPU6050_Init(void);
uint8_t MPU6050_ReadRaw(MPU6050_RawData_t *raw);
uint8_t MPU6050_ReadScaled(MPU6050_ScaledData_t *data);
uint8_t MPU6050_ReadGyro(float *gx, float *gy, float *gz);
uint8_t MPU6050_ReadAccel(float *ax, float *ay, float *az);
void MPU6050_Calibrate(uint16_t samples);
uint8_t MPU6050_IsShaking(void);
void Gyro_Compensate(void);

#ifdef __cplusplus
}
#endif

#endif


