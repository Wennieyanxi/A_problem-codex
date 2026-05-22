#ifndef __APP_MOTOR_H_
#define __APP_MOTOR_H_

#include "AllHeader.h"




#define MOTOR_P  (1.3f)
#define MOTOR_I  (0.08f)
#define MOTOR_D  (0.5f)

#define PI      (3.1415926f)

// 450RPM电机，轮子转一整圈，编码器获得的脉冲数=减速比*码盘线数*编码器脉冲（20*13*2）
#define ENCODER_CIRCLE_450           (520.0f) //1040

//小车底盘电机间距之和的一半
#define STM32Car_APB          				(64.3f)//195 105

// 轮子转一整圈的位移，单位为米
#define WHEEL_CIRCLE_MM            (150.8f)


typedef struct _pid
{
    float target_val;               //目标值
    float output_val;               //输出值
    float pwm_output;        		//PWM输出值
    float Kp,Ki,Kd;          		//定义比例、积分、微分系数
    float err;             			//定义偏差值
    float err_last;          		//定义上一个偏差值

    float err_next;                 //定义下一个偏差值, 增量式
    float integral;          		//定义积分值，位置式
} pid_t;


typedef struct _motor_data_t
{
    float speed_mm_s[2];        // 输入值，编码器计算速度
    float speed_pwm[2];         // 输出值，PID计算出PWM值
    int16_t speed_set[2];       // 速度设置值
} motor_data_t;

typedef struct _car_data
{
    int16_t Vx;
    int16_t Vy;
    int16_t Vz;
} car_data_t;

extern car_data_t car_data;

//编码器相关
void Encoder_Get_ALL(int* Encoder_all);
void Motion_Get_Encoder(void);

//PID相关
void Motor_PID_Init(void);
void PID_Set_Motor_Target(uint8_t motor_id, float target);
void PID_Clear_Motor(uint8_t motor_id);
float PID_Incre_Calc(pid_t *pid, float actual_val);
void PID_Calc_Motor(motor_data_t* motor);

//电机控制
void Motion_Set_Speed(int16_t speed_m1, int16_t speed_m2);
void Motion_Get_Speed(car_data_t* car);
void Motion_Stop(void);
void wheel_Ctrl(int16_t V_x, int16_t V_y, int16_t V_z);
void Motion_Handle(void);
void motion_car_control(int16_t V_x, int16_t V_y, int16_t V_z);


#endif

