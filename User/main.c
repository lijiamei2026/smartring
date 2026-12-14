#include "stm32f10x.h"
#include "bsp_systick.h"
#include "bsp_rgb_led.h"
#include "bsp_beep.h"
#include "bsp_key.h"
#include "bsp_usart.h"

/*
 ******************************************************************************
 * 七彩流水灯 + 外部中断按键 K1 / K2（STM32F103 标准库）
 *
 * 功能：
 *   1) RGB 三色 LED 七色循环：红 -> 绿 -> 蓝 -> 黄 -> 青 -> 紫 -> 白，每色 500ms；
 *   2) K1：按一次翻转 LED 亮/灭（亮=显示当前颜色，灭=RGB 三路全关）；
 *   3) K2：按一次翻转蜂鸣器 响/停（沿用 BEEP_On / BEEP_Off）。
 *
 * 本次改动：新增 USART1 串口接收中断回显 ——
 *   上电打印提示，之后串口助手发一个字符，单片机原样回显一个字符；
 *   K1/K2 仍由 EXTI 外部中断驱动，七色循环照常，三者互不阻塞。
 *   中断处理按键与串口接收，不使用任何定时器中断；SysTick 仅作 1ms 时基。
 *
 * 【需按原理图修改的位置】
 *   - LED 引脚 / 共阴共阳：bsp_rgb_led.h 中 RGB_LED_x_GPIO_PIN、RGB_LED_COMMON_ANODE
 *   - 按键引脚 / 上下拉 / 有效电平 / EXTI 线路：bsp_key.h 中 KEYx_* 宏
 *   - 蜂鸣器引脚 / 有效电平：bsp_beep.h 中 BEEP_GPIO_PIN、BEEP_On/BEEP_Off
 ******************************************************************************
 */

#define APP_COLOR_HOLD_MS     500U    /* 每种颜色保持时间 */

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

int main(void)
{
    uint8_t i;

    /* 中断优先级分组：2 位抢占 + 2 位子优先级 */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    SysTick_Init();          /* 1ms 滴答，Delay_ms 依赖它 */
    USART1_Config();         /* PA9/PA10 串口 115200-8-N-1，RXNE 接收中断 */
    RGB_LED_GPIO_Config();   /* PB5/PB0/PB1 推挽输出，默认全灭 */
    BEEP_Init();             /* PA8 推挽输出，默认关闭 */
    KEY_GPIO_Config();       /* PA0/PC13 输入（外部下拉，按下为高） */
    KEY_EXTI_Enable();       /* 使能 K1/K2 上升沿中断 */

    /* 上电打印提示（对应参考效果：串口助手打开即可看到这三行） */
    USART1_SendString("\r\n==== Task06 USART1 RXNE interrupt echo ====\r\n");
    USART1_SendString("Baud 115200 8-N-1. Type a char, MCU echoes it back.\r\n");
    USART1_SendString("KEY1 toggles LED, KEY2 toggles BEEP (task5 kept).\r\n");

    while (1)
    {
        /* 七色循环：红、绿、蓝、黄、青、紫、白；按键由中断异步处理 */
        for (i = 0U; i < RGB_COLOR_NUM; i++)
        {
            g_current_color = i;

            if (KEY_GetLEDState() != 0U)
            {
                APP_LED_RGB_Show(i);
            }
            else
            {
                APP_LED_RGB_Off();
            }

            Delay_ms(APP_COLOR_HOLD_MS);
        }
    }
}
