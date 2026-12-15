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
 * 本次改动：USART1 串口接收改为"一次处理一个字符"+ 文字反馈命令控制 ——
 *   串口助手发来的字符先存入缓冲区，主循环每 500ms 取一个处理，
 *   处理时回显状态文字（对应参考截图）：
 *     发 1 -> 回 "RED ON 500ms"  红灯亮 500ms 后自动灭
 *     发 2 -> 回 "RED OFF"       红灯灭
 *     发 3 -> 回 "BEEP ON"       蜂鸣器响
 *     发 4 -> 回 "BEEP OFF"      蜂鸣器停
 *     发 5 -> 回 "ALL STOPPED"   全灭 + 蜂鸣器停 + 七色循环暂停
 *   每次处理后回 ">" 提示符；执行命令时暂停七色循环保持状态。
 *   K1/K2 仍由 EXTI 外部中断驱动，二者互不阻塞。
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

/* 命令控制状态：1=命令接管（暂停七色循环），0=正常七色循环 */
static volatile uint8_t s_cmd_mode = 0U;

/* 红灯 500ms 自动熄灭的到期时刻（SysTick ms），0 = 未启动计时 */
static volatile uint32_t s_red_off_at_ms = 0U;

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
 * 串口命令解析：收到 1~5 时执行动作 + 回显状态文字 + 回 ">" 提示符
 *   发 1 -> RED ON 500ms（红灯亮 500ms 后自动灭）
 *   发 2 -> RED OFF（红灯灭）
 *   发 3 -> BEEP ON（蜂鸣器响）
 *   发 4 -> BEEP OFF（蜂鸣器停）
 *   发 5 -> ALL STOPPED（全停）
 */
static void APP_ExecCommand(uint8_t ch)
{
    uint32_t now_ms = SysTick_GetTick();

    switch (ch)
    {
        case '1':
            s_cmd_mode = 1U;
            RGB_LED_Red_On();                       /* 红灯亮 */
            s_red_off_at_ms = now_ms + 500U;         /* 500ms 后自动灭 */
            USART1_SendString("\r\nRED ON 500ms");
            break;

        case '2':
            s_cmd_mode = 1U;
            s_red_off_at_ms = 0U;                    /* 取消自动灭计时 */
            RGB_LED_All_Off();                       /* 红灯灭（全灭） */
            USART1_SendString("\r\nRED OFF");
            break;

        case '3':
            s_cmd_mode = 1U;
            BEEP_On();                              /* 蜂鸣器响 */
            USART1_SendString("\r\nBEEP ON");
            break;

        case '4':
            s_cmd_mode = 1U;
            BEEP_Off();                             /* 蜂鸣器停 */
            USART1_SendString("\r\nBEEP OFF");
            break;

        case '5':
            s_cmd_mode = 1U;                        /* 全停：LED 灭 + 蜂鸣器停 + 暂停七色循环 */
            s_red_off_at_ms = 0U;
            RGB_LED_All_Off();
            BEEP_Off();
            USART1_SendString("\r\nALL STOPPED");
            break;

        default:
            USART1_SendByte(ch);                    /* 其它字符：原样回显 */
            break;
    }

    USART1_SendString("\r\n> ");                    /* 命令处理后回提示符 */
}

int main(void)
{
    uint8_t i = 0U;
    uint8_t echo_ch;
    uint32_t last_echo_ms = 0U;
    uint32_t color_start_ms = 0U;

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
    USART1_SendString("CMD: 1=RED 500ms  2=RED OFF  3=BEEP ON  4=BEEP OFF  5=ALL STOP\r\n");
    USART1_SendString("KEY1 toggles LED, KEY2 toggles BEEP (task5 kept).\r\n\r\n> ");

    last_echo_ms = SysTick_GetTick();
    g_current_color = 0U;
    APP_LED_RGB_Show(0U);

    while (1)
    {
        uint32_t now_ms = SysTick_GetTick();

        /* 每 500ms 从缓冲区取一个字符处理（回文字 + 执行命令） */
        if ((now_ms - last_echo_ms) >= USART1_ECHO_INTERVAL_MS)
        {
            last_echo_ms = now_ms;
            if (USART1_RxBufCount() != 0U)
            {
                if (USART1_RxBufPop(&echo_ch) != 0U)
                {
                    APP_ExecCommand(echo_ch);       /* 文字反馈 + 执行控制命令 */
                }
            }
        }

        /* 红灯 500ms 到期自动熄灭（非阻塞，由 SysTick 计时） */
        if ((s_red_off_at_ms != 0U) && (now_ms >= s_red_off_at_ms))
        {
            s_red_off_at_ms = 0U;
            RGB_LED_All_Off();
        }

        /* 命令模式下不再刷新七色循环，保证红灯/蜂鸣器状态保持 */
        if (s_cmd_mode == 0U)
        {
            /* 七色循环：红、绿、蓝、黄、青、紫、白；非阻塞计时，回显不受影响 */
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
}
