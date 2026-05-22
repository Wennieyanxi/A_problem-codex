#include "bsp_enconder.h"


volatile int32_t gEncoderCount_L1 = 0;

volatile int32_t gEncoderCount_R1 = 0;

 
void GROUP1_IRQHandler(void)
{
    // 先读取 GPIOA 的中断标志（左编码器）
    uint32_t gpioA_flags = DL_GPIO_getEnabledInterruptStatus(GPIOA,
        L1_Enconder_A_pin_14_PIN | L1_Enconder_B_pin_15_PIN);

    // 再读取 GPIOB 的中断标志（右编码器）
    uint32_t gpioB_flags = DL_GPIO_getEnabledInterruptStatus(GPIOB,
        R1_Enconder_A_pin_2_PIN | R1_Enconder_B_pin_3_PIN);

//-------------------------------------------------左边电机 GPIOA----------------------------------------------- 
    if((gpioA_flags & L1_Enconder_A_pin_14_PIN) == L1_Enconder_A_pin_14_PIN)
    {
        if(!DL_GPIO_readPins(GPIOA, L1_Enconder_B_pin_15_PIN))
        {
            gEncoderCount_L1--;
        }
        else
        {
            gEncoderCount_L1++;
        }
    }
    else if((gpioA_flags & L1_Enconder_B_pin_15_PIN) == L1_Enconder_B_pin_15_PIN)
    {
        if(!DL_GPIO_readPins(GPIOA, L1_Enconder_A_pin_14_PIN))
        {
            gEncoderCount_L1++;
        }
        else
        {
            gEncoderCount_L1--;
        }
    }

//------------------------------------------右边电机 GPIOB-----------------------------------------
    if((gpioB_flags & R1_Enconder_A_pin_2_PIN) == R1_Enconder_A_pin_2_PIN)
    {
        if(!DL_GPIO_readPins(GPIOB, R1_Enconder_B_pin_3_PIN))
        {
            gEncoderCount_R1--;
        }
        else
        {
            gEncoderCount_R1++;
        }
    }
    else if((gpioB_flags & R1_Enconder_B_pin_3_PIN) == R1_Enconder_B_pin_3_PIN)
    {
        if(!DL_GPIO_readPins(GPIOB, R1_Enconder_A_pin_2_PIN))
        {
            gEncoderCount_R1++;
        }
        else
        {
            gEncoderCount_R1--;
        }
    }

    // 清除中断
    DL_GPIO_clearInterruptStatus(GPIOA, L1_Enconder_A_pin_14_PIN | L1_Enconder_B_pin_15_PIN);
    DL_GPIO_clearInterruptStatus(GPIOB, R1_Enconder_A_pin_2_PIN | R1_Enconder_B_pin_3_PIN);
}