#include "app_irtracking.h"

// 外部引用串口解析后的 8 路红外数据
extern volatile u8 IR_Data_number[8];

//巡线探头的处理 
static void track_deal_four(u8 *s1,u8 *s2,u8 *s3,u8 *s4,u8 *s5,u8 *s6,u8 *s7,u8 *s8)
{
	*s1 = IR_Data_number[0];
	*s2 = IR_Data_number[1];
	*s3 = IR_Data_number[2];
	*s4 = IR_Data_number[3];
	*s5 = IR_Data_number[4];
	*s6 = IR_Data_number[5];
	*s7 = IR_Data_number[6];
	*s8 = IR_Data_number[7];
}



/*************************PID*用PID进行巡黑线********************************/

//pid_t pid_IRR;
////增量PID
//#define IRR_PID_KP       (0) //这可能是接近最好的参数
//#define IRR_PID_KI       (0)
//#define IRR_PID_KD       (0)//kp固定情况下 不能往上调


#define IRTrack_Trun_KP (100) //350 490  250
#define IRTrack_Trun_KI (0) 
#define IRTrack_Trun_KD (1) 

int pid_output_IRR = 0;

#define IRR_SPEED 120			   //巡线速度
#define IRTrack_Minddle    0 //中间的值


float APP_ELE_PID_Calc(int8_t actual_value)
{

	float IRTrackTurn = 0;
	int8_t error;
	static int8_t error_last=0;
	static float IRTrack_Integral;//积分
	

	error=actual_value-IRTrack_Minddle;
	
	IRTrack_Integral +=error;
	
	//	//位置式pid
	IRTrackTurn=error*IRTrack_Trun_KP
							+IRTrack_Trun_KI*IRTrack_Integral
							+(error - error_last)*IRTrack_Trun_KD;
	error_last = error;
	return IRTrackTurn;
}

u8 trun_flag = 0; //0：没过了 1：过了
//x1-x8 从左往右数
void LineWalking(void)
{
	static int8_t err = 0;
	static u8 x1,x2,x3,x4,x5,x6,x7,x8;
	
	track_deal_four(&x1,&x2,&x3,&x4,&x5,&x6,&x7,&x8);
	
	//debug
//	static char bufbuf[30]={'\0'};
//	sprintf(bufbuf,"%d\t %d\t %d\t %d\t %d\t %d\t %d\t %d\t \r\n",x1,x2,x3,x4,x5,x6,x7,x8);
//	uart0_send_string((char*)bufbuf);
	static u8 no_line_count = 0;

if(x1 == 1 && x2 == 1 && x3 == 1 && x4 == 1 &&
   x5 == 1 && x6 == 1 && x7 == 1 && x8 == 1)
{
    no_line_count++;

    if(no_line_count <= 30)
    {
        // 短时间空白段：保持低速直行
        wheel_Ctrl(100, 0, 0);
        return;
    }
    else
    {
        // 丢线太久：停车保护
        wheel_Ctrl(0, 0, 0);
        return;
    }
}
else
{
    no_line_count = 0;
}
	
//优先判断
	if(x1 == 1 && x2 == 1 &&x3 == 0 &&  x4 == 0  && x5 == 0 && x6  == 0 && x7 == 1 && x8 == 1 ) //过锐角
	{
		err = 8; 
	
	}
	
  else if(x1 == 0 &&  x2 == 0  && x7 == 0 && x8 == 0 ) //俩边都亮，直跑
	{
		err = 0;
		if(trun_flag == 1)
		{
			trun_flag = 0;//走到圈了
		}
	}
	
	//优先判断
 else if(x1 == 0 &&  x3 == 0 && x4 == 0 && x5 == 0 && x8 == 0 )
	{
		err = 0;
	}
	//添加直角
	else if((x1 == 0 || x2 == 0 ) && x8 == 1) 
	{
		err = -8; 
	}
	//添加直角
	else if((x7 == 0 ||  x8 == 0) && x1 == 1) 
	{
		err = 8 ;
	}
	


	else if(x1 == 1 && x2 == 1  && x3 == 1&& x4 == 0 && x5 == 1 && x6 == 1  && x7 == 1 && x8 == 1) // 1110 1111
	{
		err = -1;
	}
	else if(x1 == 1 && x2 == 1  && x3 == 0&& x4 == 0 && x5 == 1 && x6 == 1  && x7 == 1 && x8 == 1) // 1100 1111
	{
		err = -2;
	}
	else if(x1 == 1 && x2 == 1  && x3 == 0&& x4 == 1 && x5 == 1 && x6 == 1  && x7 == 1 && x8 == 1) // 1101 1111
	{
		err = -2;
	}
	
//	else if(x1 == 1 && x2 == 0  && x3 == 1&& x4 == 1 && x5 == 1 && x6 == 1  && x7 == 1 && x8 == 1) // 1011 1111
//	{
//		err = -3;
//	}
	else if(x1 == 1 && x2 == 0  && x3 == 0&& x4 == 1 && x5 == 1 && x6 == 1  && x7 == 1 && x8 == 1) // 1001 1111
	{
		err = -3;
	}
//		else if(x1 == 0 && x2 == 0  && x3 == 1&& x4 == 1 && x5 == 1 && x6 == 1  && x7 == 1 && x8 == 1) // 0011 1111
//	{
//		err = -4;   //注释，当成直角处理
//	}
//	else if(x1 == 0 && x2 == 1  && x3 == 1&& x4 == 1 && x5 == 1 && x6 == 1  && x7 == 1 && x8 == 1) // 0111 1111
//	{
//		err = -5; //注释，当成直角处理
//	}

	

	
	
	
	else if(x1 == 1 && x2 == 1  && x3 == 1&& x4 == 1 && x5 == 0 && x6 == 1  && x7 == 1 && x8 == 1) // 1111 0111
	{
		err = 1;
	} 
	else if(x1 == 1 && x2 == 1  && x3 == 1&& x4 == 1 && x5 == 0 && x6 == 0  && x7 == 1 && x8 == 1) // 1111 0011
	{
		err = 2;
	}
	else if(x1 == 1 && x2 == 1  && x3 == 1&& x4 == 1 && x5 == 1 && x6 == 0  && x7 == 1 && x8 == 1) // 1111 1011
	{
		err = 2;
	}
	else if(x1 == 1 && x2 == 1  && x3 == 1&& x4 == 1 && x5 == 1 && x6 == 0  && x7 == 0 && x8 == 1) // 1111 1001
	{
		err = 3;
	}
	
//	else if(x1 == 1 && x2 == 1  && x3 == 1&& x4 == 1 && x5 == 1 && x6 == 1  && x7 == 0 && x8 == 1) // 1111 1101
//	{
//		err = 3;
//	}
//	else if(x1 == 1 && x2 == 1  && x3 == 1&& x4 == 1 && x5 == 1 && x6 == 1  && x7 == 0 && x8 == 0) // 1111 1100
//	{
//		err = 4; ///当成直角处理
//	}
//		else if(x1 == 1 && x2 == 1  && x3 == 1&& x4 == 1 && x5 == 1 && x6 == 1  && x7 == 1 && x8 == 0) // 1111 1110
//	{
//		err = 5; //当成直角处理
//	}
	

	
 
	else if(x1 == 1 &&x2 == 1 &&x3 == 1 && x4 == 0 && x5 == 0 && x6 == 1 && x7 == 1&& x8 == 1) //直走
	{
		err = 0;
	}
	
	
	
	//剩下的就保持上一个状态	
		pid_output_IRR = (int)(APP_ELE_PID_Calc(err));

	if(pid_output_IRR > 800)
	{
		pid_output_IRR = 800;
	}
	else if(pid_output_IRR < -800)
	{
		pid_output_IRR = -800;
	}

	wheel_Ctrl(IRR_SPEED, 0, pid_output_IRR);

}

