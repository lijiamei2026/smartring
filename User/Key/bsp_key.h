#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "stm32f10x.h"

/*
 ******************************************************************************
 * 野火 STM32F103 指南者 —— K1 / K2 按键驱动（外部中断 EXTI 版）
 *
 * 【原理图核对】原理图第 2 页“按键”电路：
 *   K1 -> KEY1 网络 -> PA0 ；K2 -> KEY2 网络 -> PC13
 *   R4/R5 = 4.7K 下拉到 GND，按键另一端接 3V3 -> 按下为高电平。
 *
 * 【中断方案】按键由 EXTI 外部中断驱动（不是定时器中断）：
 *   K1(PA0)  -> EXTI_Line0  -> EXTI0_IRQn
 *   K2(PC13) -> EXTI_Line13 -> EXTI15_10_IRQn
 *   触发沿选择“上升沿”：未按下=低，按下=高，0->1 正是按下沿，
 *   按住不放不会再触发，天然避免“按住连跳”。
 *   消抖在中断服务函数里用短 for 循环完成，不占用任何定时器。
 *
 * 【需按原理图修改】端口/引脚、上拉下拉、有效电平见下面宏。
 ******************************************************************************
 */

/* 【按原理图修改点 1：按键端口/引脚/EXTI 线路】 */
#define KEY1_GPIO_PORT        GPIOA
#define KEY1_GPIO_CLK         RCC_APB2Periph_GPIOA
#define KEY1_GPIO_PIN         GPIO_Pin_0         /* PA0：KEY1 */
#define KEY1_GPIO_PORT_SOURCE GPIO_PortSourceGPIOA
#define KEY1_GPIO_PIN_SOURCE  GPIO_PinSource0
#define KEY1_EXTI_LINE        EXTI_Line0         /* PA0 -> EXTI0 */
#define KEY1_EXTI_IRQn        EXTI0_IRQn

#define KEY2_GPIO_PORT        GPIOC
#define KEY2_GPIO_CLK         RCC_APB2Periph_GPIOC
#define KEY2_GPIO_PIN         GPIO_Pin_13        /* PC13：KEY2 */
#define KEY2_GPIO_PORT_SOURCE GPIO_PortSourceGPIOC
#define KEY2_GPIO_PIN_SOURCE  GPIO_PinSource13
#define KEY2_EXTI_LINE        EXTI_Line13        /* PC13 -> EXTI15_10 */
#define KEY2_EXTI_IRQn        EXTI15_10_IRQn

/* 【按原理图修改点 2：有效电平】外部下拉、按下接 3V3 -> 按下=1；
 * 若改成上拉、按下接地，把 KEY_PRESSED_LEVEL 改为 0U，
 * 并把 EXTI 触发沿由 Rising 改为 Falling（见 bsp_key.c）。 */
#define KEY_PRESSED_LEVEL     1U

/* 短循环消抖计数（中断内执行，越短越好；手感不对再微调） */
#define KEY_DEBOUNCE_CNT      20000U

/* 中断优先级（抢占/子），数值越小优先级越高 */
/* FreeRTOS：中断里调用 FromISR API，抢占优先级数值必须 >= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY(5) */
#define KEY1_PRE_PRIORITY     5U
#define KEY1_SUB_PRIORITY     0U
#define KEY2_PRE_PRIORITY     5U
#define KEY2_SUB_PRIORITY     0U

void KEY_GPIO_Config(void);
void KEY_EXTI_Enable(void);
void KEY_EXTI_Disable(void);

uint8_t KEY_GetLEDState(void);   /* 1 = LED 开，0 = LED 关 */
uint8_t KEY_GetBEEPState(void);  /* 1 = 蜂鸣器响，0 = 停 */
void KEY_ToggleLED(void);        /* 翻转 LED 总开关状态（供 Key_Task 调用） */
void KEY_ToggleBEEP(void);       /* 翻转蜂鸣器状态（供 Key_Task 调用） */

/* 当前颜色由 main.c 维护，中断里点亮 LED 时用它恢复当前颜色 */
extern volatile uint8_t g_current_color;

/*
 * 由 main.c 提供，已适配本工程 bsp_rgb_led.h 的
 * RGB_LED_ColorCycle / RGB_LED_All_Off。
 */
extern void APP_LED_RGB_Show(uint8_t color);
extern void APP_LED_RGB_Off(void);

#endif /* __BSP_KEY_H */
