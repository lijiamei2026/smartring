#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "stm32f10x.h"

/*====================================================================
 * 野火指南者 STM32F103 独立按键
 *
 * 原理图确认：
 *   K1(KEY1) -> PA0
 *   K2(KEY2) -> PC13
 *   按键电路 = 外部下拉电阻 + 按键另一端接 3V3：
 *     松开：引脚被下拉电阻拉到 GND  -> 低电平
 *     按下：引脚经按键接到 3V3      -> 高电平
 *   故：按下 = 高电平(1)，松开 = 低电平(0)。
 *
 * 若换成上拉接法（按下为低电平），把 KEY_PRESSED 改为 0、
 * KEY_RELEASED 改为 1 即可，其余代码不用动。
 *====================================================================*/
#define KEY_PRESSED     1
#define KEY_RELEASED    0

#define KEY1_PORT       GPIOA
#define KEY1_PIN        GPIO_Pin_0
#define KEY2_PORT       GPIOC
#define KEY2_PIN        GPIO_Pin_13
#define KEY_PORT_CLK    (RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOC)

/* 按键消抖时间，单位 ms */
#define KEY_DEBOUNCE_MS  20u

void KEY_Init(void);

/* 按下沿检测：返回 1 = 本次扫描到一次“松开 -> 按下”的跳变；
   按住不放、松开过程都返回 0，所以按住不会连续翻转。
   内部用软件循环消抖，不使用任何定时器或中断。 */
uint8_t KEY1_PressEdge(void);
uint8_t KEY2_PressEdge(void);

/* 纯软件循环延时（for 空转），不依赖 SysTick / 定时器中断。
   供按键消抖和主循环节拍共用；72MHz 下为粗略毫秒值。 */
void KEY_SoftDelay_ms(uint32_t ms);

#endif
