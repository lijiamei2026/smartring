#ifndef __BSP_SYSTICK_H
#define __BSP_SYSTICK_H

#include "stm32f10x.h"

/*
 * SysTick 滴答定时器：配置为 1ms 一次中断。
 *
 * 使用前必须把 SysTick_Handler 接到 SysTick_IncTick()，二选一：
 *   1) 用本目录提供的 stm32f10x_it.c 替换工程里的同名文件；
 *   2) 或在工程现有的 stm32f10x_it.c 中：
 *        #include "bsp_systick.h"
 *        void SysTick_Handler(void) { SysTick_IncTick(); }
 *
 * 滴答号是 uint32_t，溢出回绕也安全（用无符号减法算时间差）。
 */

void     SysTick_Init(void);
void     SysTick_IncTick(void);          /* 仅供 SysTick_Handler 调用 */
uint32_t SysTick_GetTick(void);          /* 获取自启动以来的毫秒数 */
void     Delay_ms(uint32_t ms);          /* 阻塞式毫秒延时（基于滴答） */

#endif /* __BSP_SYSTICK_H */
