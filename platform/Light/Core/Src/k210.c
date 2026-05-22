#include "k210.h"

uint8_t k210_rx_byte = 0;
volatile uint8_t k210_found = 0;
volatile int16_t k210_ex = 0;
volatile int16_t k210_ey = 0;
volatile uint8_t k210_new_data = 0;
volatile uint32_t k210_last_rx_ms = 0U;

static char k210_frame[K210_FRAME_MAX_LEN];
static uint8_t k210_index = 0;
static uint8_t k210_receiving = 0;

static uint8_t K210_ParseInt(const char **text, int16_t *value)
{
  int32_t result = 0;
  int8_t sign = 1;
  uint8_t has_digit = 0;
  const char *p = *text;

  if (*p == '-')
  {
    sign = -1;
    p++;
  }
  else if (*p == '+')
  {
    p++;
  }

  while ((*p >= '0') && (*p <= '9'))
  {
    has_digit = 1;
    result = result * 10 + (*p - '0');

    if (result > 32767)
    {
      result = 32767;
    }

    p++;
  }

  if (has_digit == 0)
  {
    return 0U;
  }

  *value = (int16_t)(result * sign);
  *text = p;
  return 1U;
}

void K210_Init(void)
{
  k210_rx_byte = 0U;
  k210_found = 0U;
  k210_ex = 0;
  k210_ey = 0;
  k210_new_data = 0U;
  k210_last_rx_ms = HAL_GetTick();
  k210_index = 0U;
  k210_receiving = 0U;
}

uint8_t K210_ParseFrame(char *frame)
{
  int16_t found = 0;
  int16_t ex = 0;
  int16_t ey = 0;
  const char *p = frame;

  if (K210_ParseInt(&p, &found) == 0U)
  {
    return 0U;
  }

  if ((found != 0) && (found != 1))
  {
    return 0U;
  }

  if (*p != ',')
  {
    return 0U;
  }
  p++;

  if (K210_ParseInt(&p, &ex) == 0U)
  {
    return 0U;
  }

  if (*p != ',')
  {
    return 0U;
  }
  p++;

  if (K210_ParseInt(&p, &ey) == 0U)
  {
    return 0U;
  }

  if (*p != '\0')
  {
    return 0U;
  }

  k210_found = (uint8_t)found;
  if (k210_found != 0U)
  {
    k210_ex = ex;
    k210_ey = ey;
  }
  else
  {
    k210_ex = 0;
    k210_ey = 0;
  }

  k210_new_data = 1U;
  k210_last_rx_ms = HAL_GetTick();
  return 1U;
}

void K210_ReceiveByte(uint8_t byte)
{
  if (byte == '#')
  {
    k210_receiving = 1U;
    k210_index = 0U;
    return;
  }

  if (k210_receiving == 0U)
  {
    return;
  }

  if (byte == '!')
  {
    k210_frame[k210_index] = '\0';
    k210_receiving = 0U;
    k210_index = 0U;
    (void)K210_ParseFrame(k210_frame);
    return;
  }

  if (k210_index < (K210_FRAME_MAX_LEN - 1U))
  {
    k210_frame[k210_index] = (char)byte;
    k210_index++;
  }
  else
  {
    k210_receiving = 0U;
    k210_index = 0U;
  }
}

void K210_ClearNewDataFlag(void)
{
  k210_new_data = 0U;
}

uint8_t K210_IsLost(void)
{
  return ((HAL_GetTick() - k210_last_rx_ms) > K210_LOST_TIMEOUT_MS) ? 1U : 0U;
}
