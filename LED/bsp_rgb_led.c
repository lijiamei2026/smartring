#include "bsp_rgb_led.h"

void RGB_LED_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    /* 开启 GPIOB 时钟 */
    RCC_APB2PeriphClockCmd(RGB_LED_PORT_CLK, ENABLE);

    /* PB0/PB1/PB5 推挽输出，50MHz */
    GPIO_InitStructure.GPIO_Pin   = RGB_LED_PIN_ALL;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(RGB_LED_PORT, &GPIO_InitStructure);

    /* 上电默认熄灭 */
    RGB_LED_Off();
}

/* 设置任意组合色：r/g/b 取 1 点亮对应通道，0 熄灭 */
void RGB_LED_SetColor(uint8_t r, uint8_t g, uint8_t b)
{
    /* 先全部熄灭，再点亮需要的通道 */
    RGB_LED_OFF(RGB_LED_PIN_ALL);

    if (r) {
        RGB_LED_ON(RGB_LED_R_PIN);
    }
    if (g) {
        RGB_LED_ON(RGB_LED_G_PIN);
    }
    if (b) {
        RGB_LED_ON(RGB_LED_B_PIN);
    }
}

/* 三原色 */
void RGB_LED_RedOn(void)
{
    RGB_LED_SetColor(1, 0, 0);
}

void RGB_LED_GreenOn(void)
{
    RGB_LED_SetColor(0, 1, 0);
}

void RGB_LED_BlueOn(void)
{
    RGB_LED_SetColor(0, 0, 1);
}

/* 组合色：红+绿=黄，绿+蓝=青，红+蓝=品红，红+绿+蓝=白 */
void RGB_LED_YellowOn(void)
{
    RGB_LED_SetColor(1, 1, 0);
}

void RGB_LED_CyanOn(void)
{
    RGB_LED_SetColor(0, 1, 1);
}

void RGB_LED_MagentaOn(void)
{
    RGB_LED_SetColor(1, 0, 1);
}

void RGB_LED_WhiteOn(void)
{
    RGB_LED_SetColor(1, 1, 1);
}

void RGB_LED_Off(void)
{
    RGB_LED_OFF(RGB_LED_PIN_ALL);
}
