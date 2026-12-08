#include "stm32f10x.h"
#include "bsp_beep.h"
#include "bsp_systick.h"
#include "beep_sm.h"

/**
  * @brief  主函数：蜂鸣器“两短一长”循环
  *
  * 接线依据：野火《指南者》原理图第 3 页，BEEP 接 PA8，高电平响。
  * 使用方法：把本目录的 6 个文件加入工程 User 组；
  *           SysTick_Handler 用本目录的 stm32f10x_it.c 替换原文件，
  *           或在原 stm32f10x_it.c 的 SysTick_Handler 里调用 SysTick_IncTick()。
  */
int main(void)
{
    SysTick_Init();    /* 1ms 滴答：状态机计时 + Delay_ms 都依赖它 */
    BEEP_Init();       /* PA8 推挽输出，默认关 */
    BeepSM_Init();     /* 状态机复位 */
    BeepSM_Start();    /* 启动：短-短-长-停，无限循环 */

    while (1)
    {
        BeepSM_Update();   /* 非阻塞状态机；其他任务可继续写在这里 */

        /* 如需阻塞延时，可直接使用 SysTick 实现的 Delay_ms，例如：
         * Delay_ms(10);
         */
    }
}

/*********************************************END OF FILE**********************/
