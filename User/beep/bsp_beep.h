#ifndef __BSP_BEEP_H
#define __BSP_BEEP_H

#include "stm32f10x.h"

/*
 * 野火“指南者”开发板蜂鸣器驱动（原理图第 3 页）：
 *   BEEP 网络 -> PA8 --R19(1K)-- S8050 基极
 *   S8050 发射极接 GND，集电极接 BEEP1，蜂鸣器另一端接 3V3
 *   结论：PA8 输出高电平 -> 三极管导通 -> 蜂鸣器响；低电平 -> 关。
 */

#define BEEP_GPIO_PORT      GPIOA
#define BEEP_GPIO_CLK       RCC_APB2Periph_GPIOA
#define BEEP_GPIO_PIN       GPIO_Pin_8

void BEEP_Init(void);
void BEEP_On(void);
void BEEP_Off(void);
void BEEP_Toggle(void);
uint8_t BEEP_IsOn(void);

#endif /* __BSP_BEEP_H */
