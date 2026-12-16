#include "bsp_key.h"
#include "bsp_beep.h"

/* FreeRTOS：按键中断只发消息，具体动作交给 Key_Task（事件驱动） */
extern void App_PostKeyFromISR(uint8_t key_id);

/*
 * 中断方式按键：
 *   按下 -> EXTI 上升沿 -> 进入中断 -> 短延时消抖 -> 确认仍按下 -> 翻转状态。
 *   翻转后立刻刷新输出（LED / 蜂鸣器），不等主循环，响应更灵敏。
 *   不使用任何定时器中断；SysTick 仅作 1ms 时基给 Delay_ms 用。
 */

static volatile uint8_t s_led_on  = 1U;   /* LED 总开关：上电默认开 */
static volatile uint8_t s_beep_on = 0U;   /* 蜂鸣器：上电默认停 */

/*
 * 【按原理图修改点 3：GPIO 模式】
 * 外部已有 4.7K 下拉，这里配内部下拉增强抗干扰；
 * 若硬件为上拉，改为 GPIO_Mode_IPU，且触发沿改 Falling。
 */
void KEY_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    /* EXTI 需要 AFIO 时钟 */
    RCC_APB2PeriphClockCmd(KEY1_GPIO_CLK | KEY2_GPIO_CLK | RCC_APB2Periph_AFIO, ENABLE);

    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPD;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;

    GPIO_InitStructure.GPIO_Pin = KEY1_GPIO_PIN;
    GPIO_Init(KEY1_GPIO_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = KEY2_GPIO_PIN;
    GPIO_Init(KEY2_GPIO_PORT, &GPIO_InitStructure);
}

/* EXTI + NVIC 初始化：上升沿触发，按下沿进中断 */
void KEY_EXTI_Enable(void)
{
    EXTI_InitTypeDef EXTI_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    /* 把 PA0、PC13 映射到 EXTI 线路 */
    GPIO_EXTILineConfig(KEY1_GPIO_PORT_SOURCE, KEY1_GPIO_PIN_SOURCE);
    GPIO_EXTILineConfig(KEY2_GPIO_PORT_SOURCE, KEY2_GPIO_PIN_SOURCE);

    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;   /* 按下=高 -> 上升沿 */
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;

    EXTI_InitStructure.EXTI_Line = KEY1_EXTI_LINE;
    EXTI_Init(&EXTI_InitStructure);

    EXTI_InitStructure.EXTI_Line = KEY2_EXTI_LINE;
    EXTI_Init(&EXTI_InitStructure);

    /* K1 */
    NVIC_InitStructure.NVIC_IRQChannel                   = KEY1_EXTI_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = KEY1_PRE_PRIORITY;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = KEY1_SUB_PRIORITY;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    /* K2：PC13 属于 EXTI15_10 共用通道 */
    NVIC_InitStructure.NVIC_IRQChannel                   = KEY2_EXTI_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = KEY2_PRE_PRIORITY;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = KEY2_SUB_PRIORITY;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    EXTI_ClearITPendingBit(KEY1_EXTI_LINE | KEY2_EXTI_LINE);
}

void KEY_EXTI_Disable(void)
{
    NVIC_InitTypeDef NVIC_InitStructure;

    NVIC_InitStructure.NVIC_IRQChannelCmd = DISABLE;

    NVIC_InitStructure.NVIC_IRQChannel = KEY1_EXTI_IRQn;
    NVIC_Init(&NVIC_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel = KEY2_EXTI_IRQn;
    NVIC_Init(&NVIC_InitStructure);
}

/* 中断内短循环消抖，不用 SysTick，也不用 Delay_ms */
static void KEY_DebounceDelay(void)
{
    volatile uint32_t i;
    for (i = 0U; i < KEY_DEBOUNCE_CNT; i++)
    {
        __NOP();
    }
}

/*
 * 翻转 LED 总开关状态（供 Key_Task 调用；中断不再直接操作硬件）
 */
void KEY_ToggleLED(void)
{
    s_led_on = (s_led_on == 0U) ? 1U : 0U;
}

/*
 * 翻转蜂鸣器状态（供 Key_Task 调用）
 */
void KEY_ToggleBEEP(void)
{
    s_beep_on = (s_beep_on == 0U) ? 1U : 0U;
}

/*
 * K1 中断服务函数：PA0 -> EXTI0
 * FreeRTOS：中断里消抖后只发按键消息给 Key_Task，不直接翻转/操作硬件。
 */
void EXTI0_IRQHandler(void)
{
    if (EXTI_GetITStatus(KEY1_EXTI_LINE) != RESET)
    {
        KEY_DebounceDelay();
        if (GPIO_ReadInputDataBit(KEY1_GPIO_PORT, KEY1_GPIO_PIN) == KEY_PRESSED_LEVEL)
        {
            App_PostKeyFromISR(1U);    /* K1 -> Key_Task */
        }
        EXTI_ClearITPendingBit(KEY1_EXTI_LINE);
    }
}

/*
 * K2 中断服务函数：PC13 -> EXTI15_10
 * FreeRTOS：中断里消抖后只发按键消息给 Key_Task。
 */
void EXTI15_10_IRQHandler(void)
{
    if (EXTI_GetITStatus(KEY2_EXTI_LINE) != RESET)
    {
        KEY_DebounceDelay();
        if (GPIO_ReadInputDataBit(KEY2_GPIO_PORT, KEY2_GPIO_PIN) == KEY_PRESSED_LEVEL)
        {
            App_PostKeyFromISR(2U);    /* K2 -> Key_Task */
        }
        EXTI_ClearITPendingBit(KEY2_EXTI_LINE);
    }
}

uint8_t KEY_GetLEDState(void)
{
    return s_led_on;
}

uint8_t KEY_GetBEEPState(void)
{
    return s_beep_on;
}
