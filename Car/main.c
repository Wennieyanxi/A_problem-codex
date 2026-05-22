#include "AllHeader.h"

extern u8 g_new_package_flag;

//extern int Encoder_speed_now[];

char buf[35] = {'\0'};
//主函数
int main(void)
{
    SYSCFG_DL_init();
	
		Motor_PID_Init();//电机pid初始化
	
		//等待红外模块正常 
		delay_ms(1000);
		delay_ms(1000);
		delay_ms(1000);
		delay_ms(1000);
	
	 //清除串口中断标志
    NVIC_ClearPendingIRQ(MYUART_INST_INT_IRQN);
    //使能串口中断
    NVIC_EnableIRQ(MYUART_INST_INT_IRQN);
	
//		NVIC_EnableIRQ(GPIO_MULTIPLE_GPIOA_INT_IRQN);//使能外部中断
		init_motor();//电机定时器打开
	
//	for(uint8_t i =0;i<1;i++)
//	{
//		send_control_data(0,0,1);//获取数值型数据
//	}
//	
	
    while (1) 
    {    
//			Motion_Set_Pwm(10,10,10,10);
			
//			if(g_new_package_flag == 1)
//			{
//				g_new_package_flag = 0;
//				Deal_Usart_Data();//处理数据
//				
//				
//			}
//			
			//使用io
			LineWalking();//巡线pid
			
			
			
       
    }
} 



