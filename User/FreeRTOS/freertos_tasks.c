#include "app_config.h"
#include "bsp_systick.h"      /* SysTick_GetTick（仅 DHT11 起始信号用 Delay_ms） */
#include "bsp_rgb_led.h"
#include "bsp_beep.h"
#include "bsp_key.h"
#include "bsp_usart.h"
#include "bsp_dht11.h"

/*
 ******************************************************************************
 * FreeRTOS 多任务：1 个主任务管理 5 个子任务
 *
 *   main()               硬件初始化 + 创建主任务 + vTaskStartScheduler()
 *    └─ App_TaskCreate   主任务：创建队列 + 创建 5 个子任务（创建完可自行删除）
 *        ├─ LED_Task     七色循环灯（队列控制：切色 / 开关）
 *        ├─ Beep_Task    蜂鸣器：xQueueReceive 阻塞等待（事件驱动，参考截图）
 *        ├─ Key_Task     按键：等 EXTI 发来的消息，K1->LED, K2->BEEP
 *        ├─ Uart_Task    串口：等字符，回显 + 命令 1~5
 *        └─ DHT11_Task   温湿度：每 2s 采样打印 Temp:xxC Humi:xx%
 *
 *   ISR（不干具体活，只发消息）：
 *     EXTI0/EXTI15_10 -> App_PostKeyFromISR   -> q_key_queue
 *     USART1_RXNE     -> App_PostUartFromISR  -> q_uart_queue
 *   任务阻塞在队列上，无消息时在阻塞态、不占 CPU —— RTOS 与裸机轮询的本质差别。
 ******************************************************************************
 */

/* -------- 全局队列句柄 -------- */
QueueHandle_t q_beep_queue = NULL;
QueueHandle_t q_key_queue  = NULL;
QueueHandle_t q_uart_queue = NULL;
QueueHandle_t q_led_queue  = NULL;

/* -------- 共享状态 -------- */
volatile uint8_t g_current_color = 0U;   /* LED 当前颜色索引 0~6 */
volatile uint8_t g_cmd_mode      = 0U;   /* 1=命令接管，暂停七色自动循环 */

/* LED 控制命令：低 4 位为颜色索引，或用特殊值 */
#define LED_CMD_AUTO        0xFFU        /* 恢复自动七色循环 */

/*---------------- 小工具：发送 1~2 位十进制 / 十六进制 ----------------*/
static void APP_SendDigits(uint8_t val)
{
    if (val >= 100U) { val = 99U; }
    if (val >= 10U)  { USART1_SendByte((uint8_t)('0' + (val / 10U))); }
    USART1_SendByte((uint8_t)('0' + (val % 10U)));
}

static void APP_PrintDHT11(const DHT11_Data_TypeDef *pData)
{
    USART1_SendString("Temp:");
    if ((pData->temp_dec & 0x80U) != 0U)      /* bit7=1 负温度 */
    {
        USART1_SendByte('-');
    }
    APP_SendDigits(pData->temp_int);
    USART1_SendString("C Humi:");
    APP_SendDigits(pData->humi_int);
    USART1_SendString("%\r\n");
}

/*============================================================================
 * 子任务 1：LED 七色循环灯
 *   默认自动循环（每 500ms 一色）；从 q_led_queue 收到命令时：
 *     LED_CMD_AUTO       -> 恢复自动循环
 *     0~6                -> 固定显示该颜色（命令接管）
 *   用任务通知/队列阻塞代替裸机非阻塞计时，节奏由 vTaskDelay 精确控制。
 *============================================================================*/
void LED_Task(void *pvParameters)
{
    uint8_t cmd;
    uint8_t color = 0U;

    (void)pvParameters;

    while (1)
    {
        if (g_cmd_mode == 0U)
        {
            /* 自动七色循环：K1 关灯时由 KEY 任务把 LED 全关 */
            g_current_color = color;
            if (KEY_GetLEDState() != 0U)
            {
                RGB_LED_ColorCycle(color);
            }
            else
            {
                RGB_LED_All_Off();
            }
            color++;
            if (color >= RGB_COLOR_NUM) { color = 0U; }
            vTaskDelay(pdMS_TO_TICKS(500));
        }
        else
        {
            /* 命令接管：阻塞等 LED 队列消息（图片教学点：不轮询、不占 CPU） */
            if (xQueueReceive(q_led_queue, &cmd, portMAX_DELAY) == pdTRUE)
            {
                if (cmd == LED_CMD_AUTO)
                {
                    g_cmd_mode = 0U;             /* 恢复自动循环 */
                }
                else if (cmd < RGB_COLOR_NUM)
                {
                    g_current_color = cmd;
                    RGB_LED_ColorCycle(cmd);     /* 固定颜色 */
                }
            }
        }
    }
}

/*============================================================================
 * 子任务 2：蜂鸣器任务（完全对齐参考截图 beep_task.c 的写法）
 *   阻塞等待队列消息，收到 KEY2 / 串口命令才动作。
 *============================================================================*/
void Beep_Task(void *pvParameters)
{
    BeepMsg_t msg;

    (void)pvParameters;
    BEEP_Off();

    while (1)
    {
        /* 阻塞等待消息；无消息时本任务不运行，CPU 完全让给其它任务 */
        if (xQueueReceive(q_beep_queue, &msg, portMAX_DELAY) == pdTRUE)
        {
            if (msg.beep_on)
            {
                BEEP_On();
            }
            else
            {
                BEEP_Off();
            }
        }
    }
}

/*============================================================================
 * 子任务 3：按键任务
 *   阻塞等 EXTI 发来的按键消息：K1 -> 翻转 LED 开关，K2 -> 发蜂鸣器消息。
 *============================================================================*/
void Key_Task(void *pvParameters)
{
    KeyMsg_t key;
    BeepMsg_t beep;

    (void)pvParameters;

    while (1)
    {
        if (xQueueReceive(q_key_queue, &key, portMAX_DELAY) == pdTRUE)
        {
            if (key.key_id == 1U)
            {
                /* K1：翻转 LED 总开关（用 bsp_key 内部状态翻转接口） */
                KEY_ToggleLED();
            }
            else if (key.key_id == 2U)
            {
                /* K2：翻转蜂鸣器 —— 通过发消息给 BEEP 任务，不直接操作硬件 */
                beep.beep_on = (KEY_GetBEEPState() == 0U) ? 1U : 0U;
                KEY_ToggleBEEP();
                xQueueSend(q_beep_queue, &beep, 0U);
            }
        }
    }
}

/*============================================================================
 * 子任务 4：串口任务
 *   阻塞等串口字符：普通字符原样回显；1~5 为命令（与上一版作业一致）：
 *     1 RED ON 500ms / 2 RED OFF / 3 BEEP ON / 4 BEEP OFF / 5 ALL STOPPED
 *============================================================================*/
void Uart_Task(void *pvParameters)
{
    UartMsg_t umsg;
    BeepMsg_t beep;

    (void)pvParameters;

    while (1)
    {
        if (xQueueReceive(q_uart_queue, &umsg, portMAX_DELAY) == pdTRUE)
        {
            switch (umsg.ch)
            {
                case '1':
                    g_cmd_mode = 1U;
                    RGB_LED_Red_On();
                    USART1_SendString("\r\nRED ON 500ms\r\n> ");
                    vTaskDelay(pdMS_TO_TICKS(500));
                    RGB_LED_All_Off();
                    break;

                case '2':
                    g_cmd_mode = 1U;
                    RGB_LED_All_Off();
                    USART1_SendString("\r\nRED OFF\r\n> ");
                    break;

                case '3':
                    g_cmd_mode = 1U;
                    beep.beep_on = 1U;
                    xQueueSend(q_beep_queue, &beep, 0U);
                    USART1_SendString("\r\nBEEP ON\r\n> ");
                    break;

                case '4':
                    beep.beep_on = 0U;
                    xQueueSend(q_beep_queue, &beep, 0U);
                    USART1_SendString("\r\nBEEP OFF\r\n> ");
                    break;

                case '5':
                    g_cmd_mode = 1U;
                    RGB_LED_All_Off();
                    beep.beep_on = 0U;
                    xQueueSend(q_beep_queue, &beep, 0U);
                    USART1_SendString("\r\nALL STOPPED\r\n> ");
                    break;

                case '0':
                    /* 恢复自动七色循环 */
                    RGB_LED_All_Off();
                    beep.beep_on = 0U;
                    xQueueSend(q_beep_queue, &beep, 0U);
                    {
                        uint8_t auto_cmd = LED_CMD_AUTO;
                        xQueueSend(q_led_queue, &auto_cmd, 0U);
                    }
                    USART1_SendString("\r\nAUTO MODE\r\n> ");
                    break;

                default:
                    USART1_SendByte(umsg.ch);       /* 普通字符原样回显 */
                    break;
            }
        }
    }
}

/*============================================================================
 * 子任务 5：DHT11 温湿度任务
 *   每 2 秒采样一次并打印（FreeRTOS 用 vTaskDelay，精确且不占 CPU）。
 *============================================================================*/
void DHT11_Task(void *pvParameters)
{
    DHT11_Data_TypeDef dht;
    uint8_t ret;

    (void)pvParameters;
    DHT11_GPIO_Config();

    while (1)
    {
        vTaskDelay(pdMS_TO_TICKS(2000));     /* 通信间隔 >=2s（说明书要求） */
        ret = DHT11_Read(&dht);
        if (ret == DHT11_OK)
        {
            APP_PrintDHT11(&dht);
        }
        else if (ret == DHT11_ERR_NO_RESPONSE)
        {
            USART1_SendString("DHT11 no response (check PE6 wiring).\r\n");
        }
        else
        {
            USART1_SendString("DHT11 checksum error.\r\n");
        }
    }
}

/*============================================================================
 * 主任务：创建队列 + 5 个子任务
 *============================================================================*/
void App_TaskCreate(void *pvParameters)
{
    (void)pvParameters;

    /* 创建队列（图片里每个任务一个队列） */
    q_beep_queue = xQueueCreate(8, sizeof(BeepMsg_t));
    q_key_queue  = xQueueCreate(8, sizeof(KeyMsg_t));
    q_uart_queue = xQueueCreate(16, sizeof(UartMsg_t));
    q_led_queue  = xQueueCreate(8, sizeof(uint8_t));

    /* 主任务堆栈够用后即可删除自身（也可留着做系统心跳，这里保留做监控） */
    if ((q_beep_queue != NULL) && (q_key_queue != NULL) &&
        (q_uart_queue != NULL) && (q_led_queue != NULL))
    {
        /* 创建 5 个子任务 */
        xTaskCreate(LED_Task,    "LED",    128, NULL, 2, NULL);
        xTaskCreate(Beep_Task,   "BEEP",   128, NULL, 2, NULL);
        xTaskCreate(Key_Task,    "KEY",    128, NULL, 3, NULL);
        xTaskCreate(Uart_Task,   "UART",   192, NULL, 3, NULL);
        xTaskCreate(DHT11_Task,  "DHT11",  192, NULL, 2, NULL);
    }

    /* 主任务创建完成后删除自己，把 CPU 完全交给 5 个子任务 */
    vTaskDelete(NULL);
}

/*============================================================================
 * ISR 里调用的发送函数（在 stm32f10x_it.c 的中断里调用）
 *   用 *FromISR 版本 + portYIELD_FROM_ISR 触发任务切换。
 *============================================================================*/
void App_PostKeyFromISR(uint8_t key_id)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    KeyMsg_t msg;
    msg.key_id = key_id;

    if (q_key_queue != NULL)
    {
        xQueueSendFromISR(q_key_queue, &msg, &xHigherPriorityTaskWoken);
    }
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

void App_PostUartFromISR(uint8_t ch)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    UartMsg_t msg;
    msg.ch = ch;

    if (q_uart_queue != NULL)
    {
        xQueueSendFromISR(q_uart_queue, &msg, &xHigherPriorityTaskWoken);
    }
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}
