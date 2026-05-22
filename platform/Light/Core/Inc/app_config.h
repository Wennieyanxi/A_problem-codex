#ifndef __APP_CONFIG_H
#define __APP_CONFIG_H


/* Hardware test mode switch: set exactly one TEST_MODE_xxx macro to 1. */
#define TEST_MODE_SERVO             0U
#define TEST_MODE_K210              0U
#define TEST_MODE_MPU6050           0U
#define TEST_MODE_TRAJECTORY        0U
#define TEST_MODE_FULL              1U

#if ((TEST_MODE_SERVO + TEST_MODE_K210 + TEST_MODE_MPU6050 + TEST_MODE_TRAJECTORY + TEST_MODE_FULL) != 1U)
#error "Set exactly one TEST_MODE_xxx macro to 1 in app_config.h"
#endif

/* Servo test swing amplitude around center angle, in degrees. */
#define SERVO_TEST_SWING_ANGLE      12.0f

/* Servo test step interval, in milliseconds. */
#define SERVO_TEST_STEP_PERIOD_MS   1000U

/* Yaw servo type: 1 means 360-degree position servo, not continuous-rotation servo. */
#define SERVO_YAW_IS_360_POSITION_SERVO  1U

/* Yaw physical center angle, in the servo's 0~360 degree coordinate. */
#define SERVO_YAW_CENTER_PHYSICAL_ANGLE  180.0f

/* Yaw relative angle safety range around center, in degrees. */
#define SERVO_YAW_MIN_REL_ANGLE          -180.0f
#define SERVO_YAW_MAX_REL_ANGLE          180.0f

/* Legacy yaw angle range kept for old 0~180 style callers. */
#define SERVO_YAW_MIN_ANGLE              10.0f
#define SERVO_YAW_MAX_ANGLE              170.0f

/* Yaw pulse width range for 0~360 degree physical position mapping. */
#define SERVO_YAW_MIN_US                 500U
#define SERVO_YAW_MAX_US                 2500U

/* Servo angle limits for pitch axis, in degrees. */
#define SERVO_PITCH_MIN_ANGLE            10.0f
#define SERVO_PITCH_MAX_ANGLE            170.0f

/* Servo center angle used by pitch and legacy yaw callers, in degrees. */
#define SERVO_CENTER_ANGLE               90.0f

/* Pitch servo pulse width range, in microseconds. */
#define SERVO_MIN_US                     500U
#define SERVO_MAX_US                     2500U

/* Safe yaw search range around center, in relative degrees. */
#define SEARCH_YAW_RANGE                 60.0f

/* Search yaw scan speed in relative degrees per second. */
#define SEARCH_YAW_SPEED_DPS             20.0f

/* Pitch angle held during target search, in degrees. */
#define SEARCH_PITCH_DEFAULT_ANGLE       SERVO_CENTER_ANGLE

/* K210 UART baudrate, must match USART1 CubeMX setting. */
#define K210_UART_BAUDRATE           115200U

/* Maximum cached payload length between '#' and '!'. */
#define K210_FRAME_MAX_LEN           32U

/* Timeout used later to judge vision target loss, in milliseconds. */
#define K210_LOST_TIMEOUT_MS         300U

/* Static aiming proportional gain for horizontal error. */
#define AIM_KP_X                     0.02f

/* Static aiming proportional gain for vertical error. */
#define AIM_KP_Y                     0.02f

/* Aim error low-pass filter coefficient. */
#define AIM_FILTER_ALPHA            0.25f

/* Horizontal deadzone in K210 error units. */
#define AIM_DEADZONE_X               3

/* Vertical deadzone in K210 error units. */
#define AIM_DEADZONE_Y               3

/* Maximum servo angle change per Aim_Update call, in degrees. */
#define AIM_MAX_STEP_PER_UPDATE      1.0f

/* Consecutive in-deadzone frames required before declaring aim locked. */
#define AIM_LOCK_COUNT_REQUIRED     5U

/* TI car measured lap time, used by STM32 open-loop trajectory timing. */
#define CAR_LAP_TIME_MS              17300U

/* Trajectory output refresh period, in milliseconds. */
#define TRAJECTORY_UPDATE_PERIOD_MS  10U

/* Circle trajectory radius parameter, in servo angle degrees. */
#define CIRCLE_RADIUS_PARAM          10.0f

/* Rectangle trajectory width parameter, in servo angle degrees. */
#define RECT_WIDTH_PARAM             28.0f

/* Rectangle trajectory height parameter, in servo angle degrees. */
#define RECT_HEIGHT_PARAM            18.0f

/* MPU6050 first-order low-pass filter coefficient. */
#define MPU6050_FILTER_ALPHA         0.20f

/* MPU6050 gyro calibration sample count while the car is still. */
#define MPU6050_CALIB_SAMPLES        200U

/* Reserved switch for future gyro compensation into gimbal control. */
#define GYRO_COMP_ENABLE             0U/* Enable gyro offset overlay on top of K210 aiming; keep 0 until direction is verified. */
#define GYRO_COMP_ENABLE             0U

/* Enable gyro shaking judgement for debug or future lock filtering. */
#define GYRO_STABLE_CHECK_ENABLE     1U

/* Yaw gyro compensation gain; keep 0 or very small before field direction test. */
#define GYRO_YAW_GAIN                0.0f

/* Pitch gyro compensation gain; keep 0 or very small before field direction test. */
#define GYRO_PITCH_GAIN              0.0f

/* Maximum gyro compensation offset added to servo angle, in degrees. */
#define GYRO_COMP_MAX_ANGLE          3.0f

/* Compensation decay per update, closer to 1.0 keeps offset longer. */
#define GYRO_COMP_DECAY              0.90f

/* Shaking threshold for filtered gyro values, in deg/s. */
#define GYRO_SHAKE_THRESHOLD         20.0f

#endif
