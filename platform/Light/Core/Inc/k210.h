#ifndef __K210_H
#define __K210_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include "app_config.h"
#include <stdint.h>

extern uint8_t k210_rx_byte;
extern volatile uint8_t k210_found;
extern volatile int16_t k210_ex;
extern volatile int16_t k210_ey;
extern volatile uint8_t k210_new_data;
extern volatile uint32_t k210_last_rx_ms;

void K210_Init(void);
void K210_ReceiveByte(uint8_t byte);
uint8_t K210_ParseFrame(char *frame);
void K210_ClearNewDataFlag(void);
uint8_t K210_IsLost(void);

#ifdef __cplusplus
}
#endif

#endif

