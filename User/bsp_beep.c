#include "bsp_beep.h"

/**
  * @brief  初始化蜂鸣器 GPIO（PA8，推挽输出，默认关闭）
  * @param  无
  * @retval 无
  */
void BEEP_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(BEEP_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = BEEP_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_GPIO_PORT, &GPIO_InitStructure);

    BEEP_Off();   /* 上电默认不响 */
}

/**
  * @brief  打开蜂鸣器（PA8 输出高电平）
  */
void BEEP_On(void)
{
    GPIO_SetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN);
}

/**
  * @brief  关闭蜂鸣器（PA8 输出低电平）
  */
void BEEP_Off(void)
{
    GPIO_ResetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN);
}

/**
  * @brief  翻转蜂鸣器状态
  */
void BEEP_Toggle(void)
{
    if (BEEP_IsOn())
    {
        BEEP_Off();
    }
    else
    {
        BEEP_On();
    }
}

/**
  * @brief  读取蜂鸣器当前是否打开
  * @retval 1：响；0：关
  */
uint8_t BEEP_IsOn(void)
{
    return (GPIO_ReadOutputDataBit(BEEP_GPIO_PORT, BEEP_GPIO_PIN) == Bit_SET) ? 1u : 0u;
}
