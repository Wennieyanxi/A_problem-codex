#ifndef __APP_USART_H_
#define __APP_USART_H_

#include "board.h"

#define IR_Num 8 //探头数量
#define Package_size 100

extern volatile u8 IR_Data_number[8];
extern u16 IR_Data_Anglo[];
extern u8 g_Amode_Data ;//模拟型标志
extern u8 g_Dmode_Data ;//数字型标志

extern u8 new_package[Package_size];
extern volatile u8 g_new_package_flag;

void Deal_Usart_Data(char* new_packagep);
void Deal_Usart_AData(char* new_packagep);
void Deal_IR_Usart(u8 rxtemp);


void send_control_data(u8 adjust,u8 aData,u8 dData);
void splitString(char* mystrArray[],char *str, const char *delimiter) ;
#endif

