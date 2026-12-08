#include "beep_sm.h"
#include "bsp_beep.h"
#include "bsp_systick.h"

/* 时序参数（ms）：改这里就能调“短”和“长”的长度 */
#define BEEP_SHORT_ON_MS      100u    /* 短鸣时长 */
#define BEEP_SHORT_OFF_MS     120u    /* 短鸣之间的停顿 */
#define BEEP_LONG_ON_MS       600u    /* 长鸣时长 */
#define BEEP_GROUP_GAP_MS     800u    /* 两短一长结束后的间隔 */

/* 各状态持续时间，顺序必须与 beep_sm.h 中的枚举一致 */
static const uint16_t s_stateDurationMs[BEEP_SM_STATE_NUM] =
{
    0u,                    /* BEEP_SM_STOP */
    BEEP_SHORT_ON_MS,      /* BEEP_SM_SHORT1_ON */
    BEEP_SHORT_OFF_MS,     /* BEEP_SM_SHORT1_OFF */
    BEEP_SHORT_ON_MS,      /* BEEP_SM_SHORT2_ON */
    BEEP_SHORT_OFF_MS,     /* BEEP_SM_SHORT2_OFF */
    BEEP_LONG_ON_MS,       /* BEEP_SM_LONG_ON */
    BEEP_GROUP_GAP_MS      /* BEEP_SM_GAP_OFF */
};

static BeepSMState s_state = BEEP_SM_STOP;
static uint32_t    s_stateEnterTick = 0;   /* 进入当前状态的滴答时刻 */

/**
  * @brief  进入新状态：记录进入时刻并同步蜂鸣器电平
  */
static void BeepSM_Enter(BeepSMState next)
{
    s_state = next;
    s_stateEnterTick = SysTick_GetTick();

    if ((next == BEEP_SM_SHORT1_ON) ||
        (next == BEEP_SM_SHORT2_ON) ||
        (next == BEEP_SM_LONG_ON))
    {
        BEEP_On();
    }
    else
    {
        BEEP_Off();
    }
}

/**
  * @brief  初始化状态机（蜂鸣器关闭）
  */
void BeepSM_Init(void)
{
    s_state = BEEP_SM_STOP;
    s_stateEnterTick = SysTick_GetTick();
    BEEP_Off();
}

/**
  * @brief  启动“两短一长”循环
  */
void BeepSM_Start(void)
{
    BeepSM_Enter(BEEP_SM_SHORT1_ON);
}

/**
  * @brief  停止循环并关闭蜂鸣器
  */
void BeepSM_Stop(void)
{
    s_state = BEEP_SM_STOP;
    BEEP_Off();
}

/**
  * @brief  状态机驱动函数，需要在主循环中反复调用
  *
  *         用滴答差判断是否超时，不使用阻塞延时，
  *         所以主循环里的其他任务不会被卡住。
  */
void BeepSM_Update(void)
{
    uint32_t elapsed;

    if (s_state == BEEP_SM_STOP)
    {
        return;
    }

    elapsed = SysTick_GetTick() - s_stateEnterTick;   /* 无符号减法，回绕安全 */
    if (elapsed < s_stateDurationMs[s_state])
    {
        return;   /* 当前状态时间未到，什么也不做 */
    }

    /* 时间到，按“短-短-长-停”的顺序迁移 */
    switch (s_state)
    {
        case BEEP_SM_SHORT1_ON:
            BeepSM_Enter(BEEP_SM_SHORT1_OFF);
            break;

        case BEEP_SM_SHORT1_OFF:
            BeepSM_Enter(BEEP_SM_SHORT2_ON);
            break;

        case BEEP_SM_SHORT2_ON:
            BeepSM_Enter(BEEP_SM_SHORT2_OFF);
            break;

        case BEEP_SM_SHORT2_OFF:
            BeepSM_Enter(BEEP_SM_LONG_ON);
            break;

        case BEEP_SM_LONG_ON:
            BeepSM_Enter(BEEP_SM_GAP_OFF);
            break;

        case BEEP_SM_GAP_OFF:
            BeepSM_Enter(BEEP_SM_SHORT1_ON);   /* 下一轮 */
            break;

        default:
            BeepSM_Stop();
            break;
    }
}

/**
  * @brief  返回当前状态（调试用）
  */
BeepSMState BeepSM_GetState(void)
{
    return s_state;
}
