#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"
#include "app_config.h"
#include "bsp_rgb_led.h"
#include "bsp_beep.h"
#include "bsp_key.h"
#include "bsp_usart.h"

/*
 ******************************************************************************
 * Task09：引入 FreeRTOS 管理 5 个实验项目（LED / BEEP / KEY / 中断UART / DHT11）
 *
 *  main() 只做三件事：
 *    1) 硬件初始化（中断 priority group = 4，供 FreeRTOS 管理）
 *    2) 创建主任务 App_TaskCreate（它再创建 5 个子任务 + 队列）
 *    3) 启动调度器 vTaskStartScheduler()，之后 CPU 完全由 RTOS 管理
 *
 *  注意：不再调用 bsp_systick 的 SysTick_Init() —— SysTick 由 FreeRTOS 接管。
 ******************************************************************************
 */

int main(void)
{
    /* 中断优先级分组：全部 4 位作为抢占优先级（FreeRTOS 要求） */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);

    /* ---- 硬件初始化 ---- */
    USART1_Config();         /* PA9/PA10 115200-8-N-1，RXNE 中断发队列 */
    RGB_LED_GPIO_Config();   /* PB5/PB0/PB1，默认全灭 */
    BEEP_Init();             /* PA8，默认关闭 */
    KEY_GPIO_Config();       /* PA0/PC13 输入 */
    KEY_EXTI_Enable();       /* K1/K2 上升沿中断 */

    /* ---- 上电提示 ---- */
    USART1_SendString("\r\n==== Task09 FreeRTOS MultiTask (LED/BEEP/KEY/UART/DHT11) ====\r\n");
    USART1_SendString("Baud 115200 8-N-1. Main task creates 5 child tasks.\r\n");
    USART1_SendString("CMD: 1=RED 2=OFF 3=BEEP_ON 4=BEEP_OFF 5=STOP 0=AUTO. Type char to echo.\r\n\r\n> ");

    /* ---- 创建主任务（由它创建队列 + 5 个子任务） ---- */
    xTaskCreate(App_TaskCreate, "AppMain", 256, NULL, 4, NULL);

    /* ---- 启动调度器：此后进入 FreeRTOS 世界，main 不再返回 ---- */
    vTaskStartScheduler();

    /* 正常不会到这里（堆内存不足时才会） */
    while (1)
    {
    }
}
