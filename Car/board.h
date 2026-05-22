
#ifndef	__BOARD_H__
#define __BOARD_H__

#include "ti_msp_dl_config.h"
#include <string.h>
#include <math.h>
#include <stdlib.h>

#define u8 uint8_t
#define u16 uint16_t

void board_init(void);



void uart0_send_char(char ch);
void uart0_send_string(char* str);



#endif
