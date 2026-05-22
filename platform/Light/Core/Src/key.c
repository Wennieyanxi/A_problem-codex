#include "key.h"

static uint8_t key_low_count = 0U;
static uint8_t key_locked = 0U;
static uint8_t key_pressed = 0U;

void Key_Init(void)
{
  key_low_count = 0U;
  key_locked = 0U;
  key_pressed = 0U;
}

void Key_Update(void)
{
  GPIO_PinState state = HAL_GPIO_ReadPin(KEY_1_GPIO_Port, KEY_1_Pin);

  if (state == GPIO_PIN_RESET)
  {
    if (key_low_count < KEY_DEBOUNCE_TICKS)
    {
      key_low_count++;
    }

    if ((key_low_count >= KEY_DEBOUNCE_TICKS) && (key_locked == 0U))
    {
      key_pressed = 1U;
      key_locked = 1U;
    }
  }
  else
  {
    key_low_count = 0U;
    key_locked = 0U;
  }
}

uint8_t Key_WasPressed(void)
{
  if (key_pressed != 0U)
  {
    key_pressed = 0U;
    return 1U;
  }

  return 0U;
}
