#include "bsp_key.h"

/* 72MHz 主频下的粗略循环校准值：volatile 空循环约 1ms。
   不依赖 SysTick / 定时器中断，符合“软件延时消抖”的要求。 */
#define SOFT_DELAY_LOOP_1MS  12000u

void KEY_SoftDelay_ms(uint32_t ms)
{
    volatile uint32_t i;

    while (ms--) {
        i = SOFT_DELAY_LOOP_1MS;
        while (i--) {
            /* 空循环，产生延时 */
        }
    }
}

void KEY_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    /* 开启 GPIOA、GPIOC（两个按键）时钟 */
    RCC_APB2PeriphClockCmd(KEY_PORT_CLK, ENABLE);

    /* PA0 / PC13：浮空输入。外部已接 4.7K 下拉电阻，
       故松开为低电平、按下为高电平，无需再配置内部上下拉。
       （若外部无下拉，可改用 GPIO_Mode_IPD 内部下拉） */
    GPIO_InitStructure.GPIO_Pin  = KEY1_PIN | KEY2_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;

    GPIO_Init(KEY1_PORT, &GPIO_InitStructure);
    GPIO_Init(KEY2_PORT, &GPIO_InitStructure);
}

/* 按键扫描状态机：记录上一次电平，仅在“松开->按下”的按下沿返回 1。
   按住不放时电平保持按下，不会重复触发，避免连跳。 */
static uint8_t KEY_CheckPress(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin, uint8_t *last_state)
{
    uint8_t level = GPIO_ReadInputDataBit(GPIOx, GPIO_Pin);
    uint8_t pressed_event = 0;

    /* 电平发生变化时才做消抖判断 */
    if (level != *last_state) {
        KEY_SoftDelay_ms(KEY_DEBOUNCE_MS);
        level = GPIO_ReadInputDataBit(GPIOx, GPIO_Pin);

        /* 消抖后确认电平确实变了：由松开变为按下 -> 按下沿 */
        if (level != *last_state) {
            if (level == KEY_PRESSED) {
                pressed_event = 1;
            }
            *last_state = level;
        }
    }

    return pressed_event;
}

uint8_t KEY1_PressEdge(void)
{
    static uint8_t s_key1_last = KEY_RELEASED;
    return KEY_CheckPress(KEY1_PORT, KEY1_PIN, &s_key1_last);
}

uint8_t KEY2_PressEdge(void)
{
    static uint8_t s_key2_last = KEY_RELEASED;
    return KEY_CheckPress(KEY2_PORT, KEY2_PIN, &s_key2_last);
}
