/**
  ******************************************************************************
  * @file    stm32f10x_it.c
  * @brief   Main Interrupt Service Routines（FreeRTOS 版本）
  *
  *  FreeRTOS 接管 SVC / PendSV：
  *    vPortSVCHandler   -> SVC_Handler     （port.c 通过 FreeRTOSConfig.h 宏映射提供）
  *    xPortPendSVHandler-> PendSV_Handler  （同上）
  *  本文件因此不再定义 SVC_Handler / PendSV_Handler，否则重复定义。
  *
  *  SysTick：本文件保留 SysTick_Handler，同时喂两个时基：
  *    xPortSysTickHandler()  -> FreeRTOS 1ms tick（调度器节拍）
  *    SysTick_IncTick()      -> bsp_systick 的 Delay_ms（DHT11 起始信号用）
  *
  *  外设中断（USART1 / EXTI）：只发消息给任务，具体动作交给任务（事件驱动）。
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "stm32f10x_it.h"
#include "bsp_systick.h"        /* SysTick_IncTick */
#include "bsp_usart.h"          /* USART1 接收中断 */

/* FreeRTOS */
#include "FreeRTOS.h"
#include "task.h"
extern void xPortSysTickHandler(void);      /* port.c 提供 */
extern void App_PostUartFromISR(uint8_t ch); /* freertos_tasks.c 提供 */

/** @addtogroup STM32F10x_StdPeriph_Template
  * @{
  */

/******************************************************************************/
/*            Cortex-M3 Processor Exceptions Handlers                         */
/******************************************************************************/

void NMI_Handler(void)
{
}

void HardFault_Handler(void)
{
    while (1) { }
}

void MemManage_Handler(void)
{
    while (1) { }
}

void BusFault_Handler(void)
{
    while (1) { }
}

void UsageFault_Handler(void)
{
    while (1) { }
}

/* SVC_Handler / PendSV_Handler 由 port.c 提供（见 FreeRTOSConfig.h 宏映射），此处不定义 */

void DebugMon_Handler(void)
{
}

/**
  * @brief  SysTick：同时喂 FreeRTOS 节拍与 bsp_systick 的 1ms 计数
  */
void SysTick_Handler(void)
{
    SysTick_IncTick();
    xPortSysTickHandler();
}

/******************************************************************************/
/*                 STM32F10x Peripherals Interrupt Handlers                   */
/******************************************************************************/

/**
  * @brief  USART1 接收中断：读到字符后发消息给 Uart_Task（不在中断里回显）。
  */
void USART1_IRQHandler(void)
{
    if (USART1_RxIrqStatus() != 0U)
    {
        uint8_t ch = USART1_ReceiveByte();   /* 读数据寄存器同时清 RXNE */
        App_PostUartFromISR(ch);             /* 发队列，任务里处理/回显 */
        USART1_ClearRxIrq();
    }
}

/**
  * @}
  */
