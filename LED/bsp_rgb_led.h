#ifndef __RGB_LED_H
#define __RGB_LED_H

#include "stm32f10x.h"

/* 野火指南者原理图：板载 RGB LED（D3，RGBLED_5MM）为共阳接法
   公共端接 3V3；绿灯 LED_G -> PB0，蓝灯 LED_B -> PB1，红灯 LED_R -> PB5，
   三路分别经限流电阻接 GPIOB。
   共阳：GPIO 输出低电平点亮，高电平熄灭。
   若换成共阴模块（公共端接 GND），把下面 RGB_LED_COMMON_ANODE 改为 0，
   点亮/熄灭的电平逻辑会自动反过来。 */
#define RGB_LED_COMMON_ANODE    1

#define RGB_LED_PORT        GPIOB
#define RGB_LED_G_PIN       GPIO_Pin_0      /* 绿灯 */
#define RGB_LED_B_PIN       GPIO_Pin_1      /* 蓝灯 */
#define RGB_LED_R_PIN       GPIO_Pin_5      /* 红灯 */
#define RGB_LED_PIN_ALL     (RGB_LED_G_PIN | RGB_LED_B_PIN | RGB_LED_R_PIN)
#define RGB_LED_PORT_CLK    RCC_APB2Periph_GPIOB

#if RGB_LED_COMMON_ANODE
/* 共阳：低电平点亮，高电平熄灭 */
#define RGB_LED_ON(pin)     GPIO_ResetBits(RGB_LED_PORT, (pin))
#define RGB_LED_OFF(pin)    GPIO_SetBits(RGB_LED_PORT, (pin))
#else
/* 共阴：高电平点亮，低电平熄灭 */
#define RGB_LED_ON(pin)     GPIO_SetBits(RGB_LED_PORT, (pin))
#define RGB_LED_OFF(pin)    GPIO_ResetBits(RGB_LED_PORT, (pin))
#endif

void RGB_LED_Init(void);
/* 组合色设置：r/g/b 取 1 表示点亮该颜色，0 表示熄灭
   电平逻辑由上面的 RGB_LED_ON/OFF 宏统一处理，共阳/共阴自动适配 */
void RGB_LED_SetColor(uint8_t r, uint8_t g, uint8_t b);

/* 三原色 */
void RGB_LED_RedOn(void);
void RGB_LED_GreenOn(void);
void RGB_LED_BlueOn(void);
/* 三原色两两组合 + 三色全亮，共七种颜色 */
void RGB_LED_YellowOn(void);    /* 红 + 绿 = 黄 */
void RGB_LED_CyanOn(void);      /* 绿 + 蓝 = 青 */
void RGB_LED_MagentaOn(void);   /* 红 + 蓝 = 品红 */
void RGB_LED_WhiteOn(void);     /* 红 + 绿 + 蓝 = 白 */
void RGB_LED_Off(void);

#endif
