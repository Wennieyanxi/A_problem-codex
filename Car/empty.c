/*
 * Copyright (c) 2021, Texas Instruments Incorporated
 * All rights reserved.
 */
#include "AllHeader.h"

extern volatile u8 g_new_package_flag;
extern u8 new_package[];

#define CONTROL_PERIOD_MS      10
#define STOP_PERIOD_MS         5
#define LAP_DISTANCE_MM        4000.0f

u8  g_target_laps = 0;       // 设置的目标圈数，1~5
u8  g_run_enable  = 0;       // 1=运行，0=停止
u8  g_lap_count   = 0;       // 当前已跑圈数
u8  g_ir_data_ready = 0;     // 1=灰度数据已就绪

uint32_t g_run_time_ms = 0;   // 当前运行时间，单位 ms

float g_total_distance_mm = 0;
float g_lap_distance_mm   = 0;

char buf[35] = {'\0'};

// ===================== 函数声明 =====================
void Key_Scan(void);        // 只做逻辑，不做初始化
void Car_Task_Reset(void);
void Car_Task_Update(void);

//主函数
int main(void)
{
    SYSCFG_DL_init();	      // 初始化
	NVIC_ClearPendingIRQ(GPIO_MULTIPLE_GPIOA_INT_IRQN);
	NVIC_EnableIRQ(GPIO_MULTIPLE_GPIOA_INT_IRQN);
	IR_usart_config();
	delay_ms(100);
	send_control_data(0, 0, 1);   // 请求八路灰度模块发送数字量数据
	  Motor_PID_Init();       // 电机PID
	
	  // 等待红外
	  delay_ms(1000);
	  delay_ms(1000);
	  delay_ms(1000);
	  delay_ms(1000);
	
	send_control_data(0, 0, 1);   // 再请求一次数字量数据，防止模块刚上电漏收
	
	  // 串口中断
//    NVIC_ClearPendingIRQ(MYUART_INST_INT_IRQN);
//    NVIC_EnableIRQ(MYUART_INST_INT_IRQN);
	
	  init_motor();           // 电机启动
	
    while (1) 
    {    
        Key_Scan();         // 按键：设置圈数 + 启动停止

		if(g_new_package_flag)
		{
			if(new_package[1] == 'D')
			{
				Deal_Usart_Data((char*)new_package);
				g_ir_data_ready = 1;
			}

			g_new_package_flag = 0;
		}
	
			if(g_run_enable)
			{
				if(g_ir_data_ready)
				{
					LineWalking();        // 根据灰度设置左右轮目标速度
					Motion_Handle();      // 编码器 PID 闭环，输出 PWM
					Car_Task_Update();    // 计时、计程、计圈
				}
				else
				{
					Motion_Stop();
				}

				if(g_lap_count >= g_target_laps)
				{
					g_run_enable = 0;
					Motion_Stop();
				}

				delay_ms(CONTROL_PERIOD_MS);
			}
			else
			{
				Motion_Stop();
				delay_ms(STOP_PERIOD_MS);
			}
    }
}

void Car_Task_Reset(void)
{
    g_lap_count = 0;
    g_run_time_ms = 0;

    g_total_distance_mm = 0;
    g_lap_distance_mm = 0;

    Motion_Stop();
}

void Car_Task_Update(void)
{
    int16_t vx_abs = car_data.Vx;

    if(vx_abs < 0)
    {
        vx_abs = -vx_abs;
    }

    // car_data.Vx 单位是 mm/s
    // 10ms 走过的距离 = 速度 * 0.01s
    float delta_distance = (float)vx_abs * CONTROL_PERIOD_MS / 1000.0f;

    // 简单防一下异常大跳变
    if(delta_distance > 100.0f)
    {
        delta_distance = 0;
    }

    g_total_distance_mm += delta_distance;
    g_lap_distance_mm += delta_distance;

    g_run_time_ms += CONTROL_PERIOD_MS;

    if(g_lap_distance_mm >= LAP_DISTANCE_MM)
    {
        g_lap_distance_mm -= LAP_DISTANCE_MM;

        if(g_lap_count < 255)
        {
            g_lap_count++;
        }
    }
}

// ===================== 【按键逻辑】纯逻辑，不操作硬件 =====================
void Key_Scan(void)
{
    static u16 cnt_set = 0;
    static u16 cnt_start = 0;
    static u8 lock_set = 0;
    static u8 lock_start = 0;

    // ---------------- PA31 设置圈数 ----------------
    if(DL_GPIO_readPins(KEY_SET_PORT, KEY_SET_PIN) == 0)
    {
        if(lock_set == 0)
        {
            cnt_set++;

            if(cnt_set >= 20)
            {
                g_target_laps++;

                if(g_target_laps > 5)
                {
                    g_target_laps = 1;
                }

                lock_set = 1;
                cnt_set = 0;
            }
        }
    }
    else
    {
        cnt_set = 0;
        lock_set = 0;
    }

    // ---------------- PA1 启动/停止 ----------------
    if(DL_GPIO_readPins(KEY_START_PORT, KEY_START_PIN) == 0)
    {
        if(lock_start == 0)
        {
            cnt_start++;

            if(cnt_start >= 20)
            {
               if(g_target_laps > 0)
				{
					if(g_run_enable == 0)
					{
						// 从停止切到运行：清零任务数据
						Car_Task_Reset();
						g_run_enable = 1;
					}
					else
					{
						// 从运行切到停止
						g_run_enable = 0;
						Motion_Stop();
					}
				}

                lock_start = 1;
                cnt_start = 0;
            }
        }
    }
    else
    {
        cnt_start = 0;
        lock_start = 0;
    }
}