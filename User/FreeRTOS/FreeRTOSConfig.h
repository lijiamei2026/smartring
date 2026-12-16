/*
 * FreeRTOSConfig.h —— 针对 STM32F103ZET6（Cortex-M3，72MHz）的配置
 *
 * 野火「指南者」+ Keil ARMCC（RVDS port）+ heap_4。
 * 关键：把 FreeRTOS 的 SVC/PendSV/SysTick handler 映射到启动文件的符号，
 *       这样 port.c 直接提供这三个中断服务，stm32f10x_it.c 里不能再定义。
 *
 * 注意：使用本配置时，main 里必须调用 NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4)
 *       （全部 4 位作为抢占优先级），且不再调用 bsp_systick 的 SysTick_Init()。
 */
#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#include "stm32f10x.h"      /* SystemCoreClock, uint32_t 等 */

/* Cortex-M3 有 4 位中断优先级 */
#define configPRIO_BITS                      4

/* ---- 调度器 / 基础 ---- */
#define configUSE_PREEMPTION                 1     /* 抢占式调度 */
#define configUSE_IDLE_HOOK                  0
#define configUSE_TICK_HOOK                  0
#define configCPU_CLOCK_HZ                   ( SystemCoreClock )
#define configTICK_RATE_HZ                   ( 1000U )          /* 1ms 节拍 */
#define configMAX_PRIORITIES                 ( 7U )
#define configMINIMAL_STACK_SIZE             ( (uint16_t)128 )  /* 单位：字(4字节) */
#define configTOTAL_HEAP_SIZE                ( (size_t)( 24 * 1024 ) )
#define configMAX_TASK_NAME_LEN              ( 16 )
#define configUSE_TRACE_FACILITY             0
#define configUSE_16_BIT_TICKS               0
#define configIDLE_SHOULD_YIELD              1
#define configUSE_MUTEXES                    1
#define configQUEUE_REGISTRY_SIZE            0
#define configCHECK_FOR_STACK_OVERFLOW       0
#define configUSE_RECURSIVE_MUTEXES          1
#define configUSE_COUNTING_SEMAPHORES        1
#define configUSE_QUEUE_SETS                 0
#define configUSE_TIME_SLICING               1
#define configUSE_NEWLIB_REENTRANT           0
#define configENABLE_BACKWARD_COMPATIBILITY  1
#define configNUM_THREAD_LOCAL_STORAGE_POINTERS 0

/* ---- V10.5.x：这些 API 需显式包含 ---- */
#define INCLUDE_vTaskDelay                   1
#define INCLUDE_vTaskDelete                  1
#define INCLUDE_vTaskSuspend                 1
#define INCLUDE_xTaskGetSchedulerState       1
#define INCLUDE_vTaskGetTickCount            1

/* ---- 任务通知（轻量级事件驱动） ---- */
#define configUSE_TASK_NOTIFICATIONS         1

/* ---- 软件定时器（本工程不用，置 0 省 RAM） ---- */
#define configUSE_TIMERS                     0

/* ---- 钩子 ---- */
#define configUSE_MALLOC_FAILED_HOOK         0

/* ---- 中断嵌套：Cortex-M3 用 BASEPRI 屏蔽 ---- */
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY       15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY  5
#define configKERNEL_INTERRUPT_PRIORITY     ( configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - configPRIO_BITS) )
#define configMAX_SYSCALL_INTERRUPT_PRIORITY ( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS) )

/* ---- 断言 ---- */
#define configASSERT( x )    if( ( x ) == 0 ) { taskDISABLE_INTERRUPTS(); for( ;; ); }

/* ---- 把 port.c 里的 SVC/PendSV handler 映射到启动文件向量表符号 ----
 *   SysTick 不映射：保留 stm32f10x_it.c 的 SysTick_Handler，
 *   在其中同时调用 xPortSysTickHandler()（喂 RTOS）和 SysTick_IncTick()（喂 Delay_ms）。
 */
#define vPortSVCHandler      SVC_Handler
#define xPortPendSVHandler   PendSV_Handler

#endif /* FREERTOS_CONFIG_H */
