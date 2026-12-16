#ifndef __APP_CONFIG_H
#define __APP_CONFIG_H

/*
 * app_config.h —— FreeRTOS 多任务工程的全局配置
 *
 * 架构（对齐参考截图 Task09_FreeRTOSMulti）：
 *   main() 只做硬件初始化 + 创建主任务 App_TaskCreate + 启动调度器；
 *   主任务 App_Task 负责创建队列和 5 个子任务，之后做系统心跳；
 *   5 个子任务：LED / BEEP / KEY / UART(中断) / DHT11。
 *   事件驱动：按键、串口的 ISR 用 xQueueSendFromISR 把消息发给队列，
 *   任务在队列上阻塞等待（portMAX_DELAY），无消息时不占 CPU。
 */

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

/* -------- 消息类型 -------- */
/* 蜂鸣器消息（BEEP 任务）：参考截图里的 BeepMsg_t */
typedef struct
{
    uint8_t beep_on;      /* 1 = 响, 0 = 停 */
} BeepMsg_t;

/* 按键消息（KEY 任务）：来自 EXTI ISR */
typedef struct
{
    uint8_t key_id;       /* 1 = K1(LED), 2 = K2(BEEP) */
} KeyMsg_t;

/* 串口消息（UART 任务）：来自 USART1 ISR */
typedef struct
{
    uint8_t ch;           /* 收到的一个字符 */
} UartMsg_t;

/* -------- 全局队列句柄（主任务里创建，ISR 里 FromISR 发送） -------- */
extern QueueHandle_t q_beep_queue;    /* BEEP 任务：收到 K2 / 串口命令的蜂鸣器控制 */
extern QueueHandle_t q_key_queue;     /* KEY 任务：EXTI 按键消息 */
extern QueueHandle_t q_uart_queue;    /* UART 任务：串口接收字符 */
extern QueueHandle_t q_led_queue;     /* LED 任务：LED 开关 / 命令控制 */

/* -------- 任务入口 -------- */
void App_TaskCreate(void *pvParameters);     /* 主任务：创建队列 + 5 个子任务 */
void LED_Task(void *pvParameters);           /* 子任务1：七色循环灯 */
void Beep_Task(void *pvParameters);          /* 子任务2：蜂鸣器（队列阻塞，事件驱动） */
void Key_Task(void *pvParameters);           /* 子任务3：按键处理 */
void Uart_Task(void *pvParameters);          /* 子任务4：串口接收/命令 */
void DHT11_Task(void *pvParameters);         /* 子任务5：DHT11 温湿度采样 */

/* -------- ISR 里调用的发送函数（由 freertos_tasks.c 实现） -------- */
void App_PostKeyFromISR(uint8_t key_id);     /* EXTI 中断里发按键消息 */
void App_PostUartFromISR(uint8_t ch);        /* 串口中断里发字符消息 */

/* -------- 供其它模块读取的 LED 当前颜色（volatile，任务/ISR 共享） -------- */
extern volatile uint8_t g_current_color;

/* 系统状态：1 = 命令接管（暂停七色自动循环） */
extern volatile uint8_t g_cmd_mode;

#endif /* __APP_CONFIG_H */
