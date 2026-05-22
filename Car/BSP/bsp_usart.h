#ifndef _BSP_OPENMV4_H_
#define _BSP_OPENMV4_H_

#include "board.h"

/* 串口缓冲区的数据长度 */
#define USART_RECEIVE_LENGTH  200

void uart1_send_char(char ch);
void uart1_send_string(char* str);
void IR_usart_config(void);
void IRDataAnalysis(void);
#endif


