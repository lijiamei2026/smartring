#include "bsp_systick.h"

/* 由 SysTick 中断每 1ms 自增一次 */
static volatile uint32_t s_tickMs = 0;

/**
  * @brief  初始化 SysTick 为 1ms 中断
  * @param  无
  * @retval 无
  */
void SysTick_Init(void)
{
    /* SysTick_Config 定义在 CMSIS 的 core_cm3.h（由 stm32f10x.h 包含） */
    if (SysTick_Config(SystemCoreClock / 1000) != 0)
    {
        /* 装载值非法（SystemCoreClock/1000 超过 24 位）时死等 */
        while (1);
    }
}

/**
  * @brief  滴答计数 +1，在 SysTick_Handler 中调用
  */
void SysTick_IncTick(void)
{
    s_tickMs++;
}

/**
  * @brief  获取当前滴答毫秒数
  */
uint32_t SysTick_GetTick(void)
{
    return s_tickMs;
}

/**
  * @brief  阻塞式毫秒延时（基于 SysTick 滴答，不占用额外定时器）
  * @param  ms 延时的毫秒数
  */
void Delay_ms(uint32_t ms)
{
    uint32_t start = SysTick_GetTick();

    /* 无符号减法：即使 s_tickMs 回绕到 0 也仍然正确 */
    while ((SysTick_GetTick() - start) < ms)
    {
    }
}
