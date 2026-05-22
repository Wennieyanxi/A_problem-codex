#include "bsp_usart.h"
#include "stdio.h"
#include "string.h"
#include "app_usart.h"


char IR_recv_buff[USART_RECEIVE_LENGTH];    // 接收缓冲区
volatile int IR_recv_length = 0;            // 接收数据长度
volatile char IR_recv_complete_flag = 0;    // 接收数据完成标志位

/******************************************************************
 * 函 数 名 称：IR_usart_config
 * 函 数 说 明：
 * 函 数 形 参：
 * 函 数 返 回：无
 * 作       者：LC
 * 备       注：LC
******************************************************************/
void IR_usart_config(void)
{
    //清除串口中断标志
    NVIC_ClearPendingIRQ(UART_1_INST_INT_IRQN);
    //使能串口中断
    NVIC_EnableIRQ(UART_1_INST_INT_IRQN);
}


//串口发送单个字符
void uart1_send_char(char ch)
{
	//当串口0忙的时候等待，不忙的时候再发送传进来的字符
	while( DL_UART_isBusy(UART_1_INST) == true );
	//发送单个字符
	DL_UART_Main_transmitData(UART_1_INST, ch);

}
//串口发送字符串
void uart1_send_string(char* str)
{
	//当前字符串地址不在结尾 并且 字符串首地址不为空
	while(*str!=0&&str!=0)
	{
		//发送字符串首地址中的字符，并且在发送完成之后首地址自增
		uart1_send_char(*str++);
	}
}

/******************************************************************
 * 函 数 名 称：IRDataAnalysis
 * 函 数 说 明：解析数据
 * 函 数 形 参：无
 * 函 数 返 回：无
 * 作       者：LC
 * 备       注：无
******************************************************************/
void IRDataAnalysis(void)
{
    char temp[60] = {0};
    char *buff = NULL;
    int head = 0;
    int end = 0;

    // 没有接收到数据 或者 数据没有接收完成 则不进行处理
    if (IR_recv_complete_flag == 0) return;

    // 关中断，防止在解析过程中接收到新数据
    __disable_irq();

    // 串口0输出接收到的数据 debug
//    printf("%s\r\n", IR_recv_buff);
		
		// 找到格式的头的第一个 '['
    while ( (IR_recv_buff[head] != '$') && (head < IR_recv_length) )
    {
        head++;
    }
    if (head == IR_recv_length)
    {
        printf("NO Find Head!!\r\n");

        // 清除接收完成标志位，等待下一次接收
        IR_recv_complete_flag = 0;
        IR_recv_length = 0;
        // 开中断
        __enable_irq();
        return;
    }
    buff = &IR_recv_buff[head];

    // 找到结尾
    while ( (buff[end] != '#') && (end < IR_recv_length) )
    {
        end++;
    }
    if ((head + end) == IR_recv_length)
    {
        printf("NO Find end!!\r\n");

        // 清除接收完成标志位，等待下一次接收
        IR_recv_complete_flag = 0;
        IR_recv_length = 0;
        // 开中断
        __enable_irq();
        return;
    }

    // 从buff里复制长度为end的字符串到temp
    if (end + 1 < sizeof(temp))
    {
        strncpy(temp, buff, end + 1);
        // strncpy函数不会补零，需手动补上
			
//				printf("buff = %s\r\n", temp); //debug
        temp[end + 1] = '\0';
				if(temp[1]=='D')
				{
							for(u8 i = 0;i<IR_Num;i++)
						{
							IR_Data_number[i] = (temp[6+i*5]-'0');//把字符转成数字
						}
				}
				printf("x1:%d\t x2:%d\t x3:%d\t x4:%d\t x5:%d\t x6:%d\t x7:%d\t x8:%d \r\n",IR_Data_number[0],IR_Data_number[1],IR_Data_number[2],IR_Data_number[3],IR_Data_number[4],IR_Data_number[5],IR_Data_number[6],IR_Data_number[7]);
    }
    else
    {
        printf("Data too large for temp buffer!!\r\n");
    }


    // 清除接收完成标志位，等待下一次接收
    IR_recv_complete_flag = 0;
    IR_recv_length = 0;
    // 清除数据
    memset(IR_recv_buff, 0, USART_RECEIVE_LENGTH);
    // 开中断
    __enable_irq();
}

// 串口的中断服务函数
void UART_1_INST_IRQHandler(void)
{
    uint8_t RecvDATA = 0;

    // 如果产生了串口中断
    switch (DL_UART_getPendingInterrupt(UART_1_INST))
    {
        case DL_UART_IIDX_RX: // 如果是接收中断
            // 接收发送过来的数据保存
            RecvDATA = DL_UART_Main_receiveData(UART_1_INST);
				
						Deal_IR_Usart(RecvDATA);

            // 检查缓冲区是否已满
//            if (IR_recv_length < USART_RECEIVE_LENGTH - 1)
//            {
//                IR_recv_buff[IR_recv_length++] = RecvDATA;
//                IR_recv_buff[IR_recv_length] = '\0';
//            }

//            // 标记接收标志
//            IR_recv_complete_flag = 1;

            break;

        default: // 其他的串口中断
            break;
    }
}

void HardFault_Handler()
{
    printf("entry Error!!!!\r\n");
}
