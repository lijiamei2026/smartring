#include "bsp_gpio.h"
#include "bsp_rgb_led.h"
#include "bsp_key.h"
#include "bsp_beep.h"

/*
 * GPIO 初始化汇总：
 *   PB5/PB0/PB1 -> RGB LED 推挽输出，共阳低电平点亮
 *   PA0/PC13    -> K1/K2 下拉输入，按下为高电平
 *   PA8         -> 蜂鸣器推挽输出，高电平响
 * 各外设的详细端口/电平宏定义见各自 bsp_xxx.h。
 */
void BSP_GPIO_Config(void)
{
    RGB_LED_GPIO_Config();
    KEY_GPIO_Config();
    BEEP_Init();                /* 沿用现有 bsp_beep 接口 */
}
