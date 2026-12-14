#ifndef __BSP_RGB_LED_H
#define __BSP_RGB_LED_H

#include "stm32f10x.h"

/*
 ******************************************************************************
 * 野火 STM32F103 指南者开发板 —— 板载 RGB 三色 LED 驱动
 *
 * 【原理图核对】野火_指南者原理图_2020-05-06.pdf 第 2 页 LED 电路：
 *   公共端接 3V3               -> 共阳接法
 *   R(红) 阴极 -> PB5，经 R26(470R) 限流
 *   G(绿) 阴极 -> PB0，经 R24(330R) 限流
 *   B(蓝) 阴极 -> PB1，经 R44(100R) 限流
 *
 * 【电平逻辑】
 *   共阳（指南者板载）：GPIO 低电平 -> 亮，高电平 -> 灭
 *   共阴（外接模块）  ：GPIO 高电平 -> 亮，低电平 -> 灭
 *
 * 【需按硬件修改的地方】RGB_LED_COMMON_ANODE、RGB_LED_x_GPIO_PIN
 *   若换成共阴 RGB 模块，只需把 RGB_LED_COMMON_ANODE 改为 0，
 *   点亮/熄灭电平会自动取反，驱动函数与主程序都不用改。
 ******************************************************************************
 */

/* 共阳 / 共阴选择：1 = 共阳（指南者板载），0 = 共阴 */
#ifndef RGB_LED_COMMON_ANODE
#define RGB_LED_COMMON_ANODE    1   /* 【按原理图修改】共阳=1，共阴=0 */
#endif

#if (RGB_LED_COMMON_ANODE == 1)
  #define RGB_LED_ON_LEVEL      0   /* 共阳：低电平点亮 */
  #define RGB_LED_OFF_LEVEL     1   /* 共阳：高电平熄灭 */
#else
  #define RGB_LED_ON_LEVEL      1   /* 共阴：高电平点亮 */
  #define RGB_LED_OFF_LEVEL     0   /* 共阴：低电平熄灭 */
#endif

/* 端口与时钟 */
#define RGB_LED_GPIO_PORT       GPIOB
#define RGB_LED_GPIO_CLK        RCC_APB2Periph_GPIOB

/* 引脚定义 */
#define RGB_LED_R_GPIO_PIN      GPIO_Pin_5    /* 【按原理图修改】红灯 R -> PB5 */
#define RGB_LED_G_GPIO_PIN      GPIO_Pin_0    /* 【按原理图修改】绿灯 G -> PB0 */
#define RGB_LED_B_GPIO_PIN      GPIO_Pin_1    /* 【按原理图修改】蓝灯 B -> PB1 */

#define RGB_LED_ALL_GPIO_PIN    (RGB_LED_R_GPIO_PIN | \
                                 RGB_LED_G_GPIO_PIN | \
                                 RGB_LED_B_GPIO_PIN)

/* 底层写引脚：state 传 RGB_LED_ON_LEVEL 或 RGB_LED_OFF_LEVEL */
#define RGB_LED_R_WRITE(state)  GPIO_WriteBit(RGB_LED_GPIO_PORT, RGB_LED_R_GPIO_PIN, (BitAction)(state))
#define RGB_LED_G_WRITE(state)  GPIO_WriteBit(RGB_LED_GPIO_PORT, RGB_LED_G_GPIO_PIN, (BitAction)(state))
#define RGB_LED_B_WRITE(state)  GPIO_WriteBit(RGB_LED_GPIO_PORT, RGB_LED_B_GPIO_PIN, (BitAction)(state))

/* 七色循环的颜色索引：红、绿、蓝、黄、青、紫、白 */
typedef enum
{
    RGB_COLOR_RED = 0,      /* 红     = R         */
    RGB_COLOR_GREEN,        /* 绿     = G         */
    RGB_COLOR_BLUE,         /* 蓝     = B         */
    RGB_COLOR_YELLOW,       /* 黄     = R + G     */
    RGB_COLOR_CYAN,         /* 青     = G + B     */
    RGB_COLOR_PURPLE,       /* 紫     = R + B     */
    RGB_COLOR_WHITE,        /* 白     = R + G + B */
    RGB_COLOR_NUM           /* 颜色总数 = 7 */
} RGB_Color_TypeDef;

/* GPIO 初始化 */
void RGB_LED_GPIO_Config(void);

/* 单色与熄灭接口 */
void RGB_LED_Red_On(void);      /* 只点亮红灯 */
void RGB_LED_Green_On(void);    /* 只点亮绿灯 */
void RGB_LED_Blue_On(void);     /* 只点亮蓝灯 */
void RGB_LED_All_Off(void);     /* 全部熄灭 */

/* 混色接口 */
void RGB_LED_Yellow_On(void);   /* 黄 = 红 + 绿 */
void RGB_LED_Cyan_On(void);     /* 青 = 绿 + 蓝 */
void RGB_LED_Purple_On(void);   /* 紫 = 红 + 蓝 */
void RGB_LED_White_On(void);    /* 白 = 红 + 绿 + 蓝 */

/* 按逻辑值设置三路：r_on/g_on/b_on = 1 表示该路亮，0 表示灭 */
void RGB_LED_SetColor(uint8_t r_on, uint8_t g_on, uint8_t b_on);

/* 按七色索引输出一种颜色，index 范围 0 ~ RGB_COLOR_NUM-1 */
void RGB_LED_ColorCycle(uint8_t index);

#endif /* __BSP_RGB_LED_H */
