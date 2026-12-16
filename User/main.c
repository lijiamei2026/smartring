#include "stm32f10x.h"
#include "bsp_systick.h"
#include "bsp_rgb_led.h"
#include "bsp_beep.h"
#include "bsp_key.h"
#include "bsp_usart.h"
#include "bsp_dht11.h"

/*
 ******************************************************************************
 * Task08：DHT11 温湿度 -> USART1 -> PC（SysTick 时基）
 *
 * 功能：
 *   1) DHT11（DATA=PE6，单总线）每 2 秒采样一次温湿度，
 *      通过 USART1 向串口助手打印一行：Temp:29C Humi:16%
 *   2) 串口助手发来的字符原样回显（Type a char to echo）；
 *   3) 保留七色循环灯（红->绿->蓝->黄->青->紫->白，每色 500ms）；
 *   4) K1：按一次翻转 LED 亮/灭；K2：按一次翻转蜂鸣器 响/停（EXTI 外部中断）。
 *
 * 所有节奏（七色灯 500ms、DHT11 采样 2s）都由 SysTick 非阻塞计时完成，
 * 不使用任何定时器中断；DHT11 单总线的 us 时序由 DWT 周期计数器实现。
 *
 * 【需按原理图修改的位置】
 *   - DHT11 数据线引脚：bsp_dht11.h 中 DHT11_GPIO_PORT / DHT11_GPIO_PIN（当前 PE6）
 *   - LED 引脚 / 共阴共阳：bsp_rgb_led.h
 *   - 按键引脚 / 有效电平 / EXTI：bsp_key.h
 *   - 蜂鸣器引脚 / 有效电平：bsp_beep.h
 ******************************************************************************
 */

#define APP_COLOR_HOLD_MS       500U     /* 每种颜色保持时间 */
#define APP_DHT11_SAMPLE_MS      2000U    /* DHT11 采样间隔（说明书要求 >=2s） */

/* 当前颜色索引（红~白 = 0~6），供 K1 中断点亮时恢复当前颜色 */
volatile uint8_t g_current_color = 0U;

/* 由 bsp_key.h 声明：中断里恢复/关闭 LED */
void APP_LED_RGB_Show(uint8_t color)
{
    RGB_LED_ColorCycle(color);
}

void APP_LED_RGB_Off(void)
{
    RGB_LED_All_Off();
}

/*
 * 发送 1~2 位十进制数（不依赖 sprintf）：val=29 -> '2','9'；val=9 -> '9'
 */
static void APP_SendDigits(uint8_t val)
{
    if (val >= 100U)
    {
        val = 99U;
    }
    if (val >= 10U)
    {
        USART1_SendByte((uint8_t)('0' + (val / 10U)));
    }
    USART1_SendByte((uint8_t)('0' + (val % 10U)));
}

/*
 * 打印一行温湿度，格式对应参考截图：Temp:29C Humi:16%
 */
static void APP_PrintDHT11(const DHT11_Data_TypeDef *pData)
{
    USART1_SendString("Temp:");
    if ((pData->temp_dec & 0x80U) != 0U)       /* bit7=1 表示负温度 */
    {
        USART1_SendByte('-');
    }
    APP_SendDigits(pData->temp_int);
    USART1_SendString("C Humi:");
    APP_SendDigits(pData->humi_int);
    USART1_SendString("%\r\n");
}

int main(void)
{
    uint8_t i = 0U;
    uint8_t echo_ch;
    uint8_t ret;
    uint32_t color_start_ms;
    uint32_t last_sample_ms;
    DHT11_Data_TypeDef dht;

    /* 中断优先级分组：2 位抢占 + 2 位子优先级 */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    SysTick_Init();          /* 1ms 滴答，Delay_ms 依赖它 */
    USART1_Config();         /* PA9/PA10 串口 115200-8-N-1，RXNE 接收中断 */
    RGB_LED_GPIO_Config();   /* PB5/PB0/PB1 推挽输出，默认全灭 */
    BEEP_Init();             /* PA8 推挽输出，默认关闭 */
    KEY_GPIO_Config();       /* PA0/PC13 输入（外部下拉，按下为高） */
    KEY_EXTI_Enable();       /* 使能 K1/K2 上升沿中断 */
    DHT11_GPIO_Config();     /* PE6 单总线，释放为高 */

    /* 上电打印提示（对应参考截图） */
    USART1_SendString("\r\n==== Task08 DHT11 -> USART1 -> PC (SysTick timing) ====\r\n");
    USART1_SendString("Baud 115200 8-N-1. Sampling DHT11 every 2 seconds.\r\n");
    USART1_SendString("KEY1 toggles LED, KEY2 toggles BEEP. Type a char to echo.\r\n\r\n");

    color_start_ms  = SysTick_GetTick();
    last_sample_ms  = SysTick_GetTick();
    g_current_color = 0U;
    APP_LED_RGB_Show(0U);

    while (1)
    {
        uint32_t now_ms = SysTick_GetTick();

        /* 字符回显：中断存缓冲，主循环取一个原样发回 */
        if (USART1_RxBufCount() != 0U)
        {
            if (USART1_RxBufPop(&echo_ch) != 0U)
            {
                USART1_SendByte(echo_ch);
            }
        }

        /* DHT11 每 2 秒采样一次并打印（非阻塞，由 SysTick 计时） */
        if ((now_ms - last_sample_ms) >= APP_DHT11_SAMPLE_MS)
        {
            last_sample_ms = now_ms;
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

        /* 七色循环：红、绿、蓝、黄、青、紫、白；非阻塞计时 */
        if ((now_ms - color_start_ms) >= APP_COLOR_HOLD_MS)
        {
            color_start_ms = now_ms;
            i++;
            if (i >= RGB_COLOR_NUM)
            {
                i = 0U;
            }
            g_current_color = i;
        }

        if (KEY_GetLEDState() != 0U)
        {
            APP_LED_RGB_Show(i);
        }
        else
        {
            APP_LED_RGB_Off();
        }
    }
}
