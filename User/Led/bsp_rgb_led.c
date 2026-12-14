#include "bsp_rgb_led.h"

/*
 * 野火 F103 指南者板载 RGB LED 驱动实现
 *
 * 原理图（共阳）：公共阳极接 3V3，
 *   R/PB5、G/PB0、B/PB1 为阴极，经限流电阻接 GPIO。
 *   低电平点亮，高电平熄灭。
 *
 * 若为共阴模块，只需在 bsp_rgb_led.h 中把 RGB_LED_COMMON_ANODE 改为 0，
 * 本文件无需改动。
 */

/*
 * 七色混光表：每项 = {R 是否亮, G 是否亮, B 是否亮}
 * 顺序与 bsp_rgb_led.h 中 RGB_Color_TypeDef 枚举一致。
 */
static const uint8_t s_rgbColorTable[RGB_COLOR_NUM][3] =
{
    {1, 0, 0},  /* 0 红     = R         */
    {0, 1, 0},  /* 1 绿     = G         */
    {0, 0, 1},  /* 2 蓝     = B         */
    {1, 1, 0},  /* 3 黄     = R + G     */
    {0, 1, 1},  /* 4 青     = G + B     */
    {1, 0, 1},  /* 5 紫     = R + B     */
    {1, 1, 1}   /* 6 白     = R + G + B */
};

/**
 * @brief  把“逻辑亮/灭”转换成实际引脚电平
 * @param  onoff : 1 = 逻辑亮，0 = 逻辑灭
 */
static uint8_t RGB_LED_Level(uint8_t onoff)
{
    return (onoff) ? RGB_LED_ON_LEVEL : RGB_LED_OFF_LEVEL;
}

/**
 * @brief  设置 RGB 三路 LED 的逻辑状态（内部函数）
 * @param  r : 1 = 红灯亮，0 = 红灯灭
 * @param  g : 1 = 绿灯亮，0 = 绿灯灭
 * @param  b : 1 = 蓝灯亮，0 = 蓝灯灭
 */
static void RGB_LED_Write(uint8_t r, uint8_t g, uint8_t b)
{
    RGB_LED_R_WRITE(RGB_LED_Level(r));
    RGB_LED_G_WRITE(RGB_LED_Level(g));
    RGB_LED_B_WRITE(RGB_LED_Level(b));
}

/**
 * @brief  RGB LED 引脚初始化
 * @note   PB5(红)、PB0(绿)、PB1(蓝) 推挽输出 50MHz，初始化后全部熄灭
 */
void RGB_LED_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    /* 使能 GPIOB 时钟（APB2 总线） */
    RCC_APB2PeriphClockCmd(RGB_LED_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = RGB_LED_ALL_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;   /* 推挽输出 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(RGB_LED_GPIO_PORT, &GPIO_InitStructure);

    /* 初始化后全部熄灭 */
    RGB_LED_All_Off();
}

/**
 * @brief  设置三色组合（用于七色循环）
 */
void RGB_LED_SetColor(uint8_t r_on, uint8_t g_on, uint8_t b_on)
{
    RGB_LED_Write(r_on, g_on, b_on);
}

/**
 * @brief  按七色索引输出一种颜色
 * @param  index : 0=红 1=绿 2=蓝 3=黄 4=青 5=紫 6=白
 */
void RGB_LED_ColorCycle(uint8_t index)
{
    if (index >= RGB_COLOR_NUM)
    {
        index = RGB_COLOR_RED;      /* 越界保护：回到红色 */
    }

    RGB_LED_Write(s_rgbColorTable[index][0],
                  s_rgbColorTable[index][1],
                  s_rgbColorTable[index][2]);
}

/**
 * @brief  只点亮红灯（PB5 输出点亮电平，其余两路熄灭）
 */
void RGB_LED_Red_On(void)
{
    RGB_LED_Write(1, 0, 0);
}

/**
 * @brief  只点亮绿灯（PB0 输出点亮电平，其余两路熄灭）
 */
void RGB_LED_Green_On(void)
{
    RGB_LED_Write(0, 1, 0);
}

/**
 * @brief  只点亮蓝灯（PB1 输出点亮电平，其余两路熄灭）
 */
void RGB_LED_Blue_On(void)
{
    RGB_LED_Write(0, 0, 1);
}

/**
 * @brief  点亮黄色（红 + 绿）
 */
void RGB_LED_Yellow_On(void)
{
    RGB_LED_Write(1, 1, 0);
}

/**
 * @brief  点亮青色（绿 + 蓝）
 */
void RGB_LED_Cyan_On(void)
{
    RGB_LED_Write(0, 1, 1);
}

/**
 * @brief  点亮紫色（红 + 蓝）
 */
void RGB_LED_Purple_On(void)
{
    RGB_LED_Write(1, 0, 1);
}

/**
 * @brief  点亮白色（红 + 绿 + 蓝）
 */
void RGB_LED_White_On(void)
{
    RGB_LED_Write(1, 1, 1);
}

/**
 * @brief  全部熄灭
 */
void RGB_LED_All_Off(void)
{
    RGB_LED_Write(0, 0, 0);
}
