#ifndef __KEY_H
#define __KEY_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include <stdint.h>

#define KEY_DEBOUNCE_TICKS  3U

void Key_Init(void);
void Key_Update(void);
uint8_t Key_WasPressed(void);

#ifdef __cplusplus
}
#endif

#endif
