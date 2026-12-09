#include "stm32f10x.h"
#include "bsp_rgb_led.h"
#include "bsp_beep.h"
#include "bsp_key.h"

/* 每种颜色点亮时间，单位 ms（用软件循环计时，不使用任何定时器/中断） */
#define RGB_LED_DELAY_MS   500u

/* 软件节拍：while 每轮短延时约 1ms，累计到 500 即换色 */
#define LOOP_TICK_MS       1u

int main(void)
{
    uint16_t tick = 0;                 /* 软件节拍计数 */
    uint8_t  color_index = 0;          /* 当前颜色序号 0~6 */
    uint8_t  led_on  = 1;              /* LED 总开关：1=七色循环显示，0=熄灭（K1 翻转） */
    uint8_t  beep_on = 0;              /* 蜂鸣器状态：1=响，0=停（K2 翻转） */

    /* 1. 外设初始化（不使用 SysTick/定时器，去掉 Delay_Init） */
    RGB_LED_Init();
    BEEP_Init();
    KEY_Init();

    while (1)
    {
        /* 2. 主循环轮询按键：仅在按下沿翻转状态，按住不连跳 */
        if (KEY1_PressEdge()) {
            led_on = !led_on;          /* K1：LED 亮/灭翻转 */
            if (!led_on) {
                RGB_LED_Off();         /* 熄灭：立即全灭 */
            }
            /* 点亮时不在此直接设色，交给下面的七色循环继续显示 */
        }

        if (KEY2_PressEdge()) {
            beep_on = !beep_on;        /* K2：蜂鸣器响/停翻转 */
            if (beep_on) {
                BEEP_ON();
            } else {
                BEEP_OFF();
            }
        }

        /* 3. 七色交替闪烁：软件计时，每 500ms 切换一种颜色
           红 -> 绿 -> 蓝 -> 黄 -> 青 -> 品红 -> 白，顺序与原来一致 */
        if (++tick >= (RGB_LED_DELAY_MS / LOOP_TICK_MS)) {
            tick = 0;
            color_index++;
            if (color_index > 6) {
                color_index = 0;
            }
        }

        /* 4. LED 总开关打开时输出当前颜色；熄灭时保持全灭 */
        if (led_on) {
            switch (color_index) {
                case 0: RGB_LED_RedOn();     break;  /* 红 */
                case 1: RGB_LED_GreenOn();   break;  /* 绿 */
                case 2: RGB_LED_BlueOn();    break;  /* 蓝 */
                case 3: RGB_LED_YellowOn();  break;  /* 黄 = 红+绿 */
                case 4: RGB_LED_CyanOn();    break;  /* 青 = 绿+蓝 */
                case 5: RGB_LED_MagentaOn(); break;  /* 品红 = 红+蓝 */
                case 6: RGB_LED_WhiteOn();   break;  /* 白 = 红+绿+蓝 */
                default: break;
            }
        }

        /* 5. 软件短延时（约 1ms），不使用定时器/中断 */
        KEY_SoftDelay_ms(LOOP_TICK_MS);
    }
}
