#ifndef __BEEP_SM_H
#define __BEEP_SM_H

#include <stdint.h>

/*
 * 蜂鸣器“两短一长”状态机：
 *   短鸣 -> 短停 -> 短鸣 -> 短停 -> 长鸣 -> 长停(间隔) -> 回到短鸣，循环
 *
 * 状态机非阻塞：只在每次 BeepSM_Update() 调用时检查滴答时间是否到，
 * 到点就切换到下一状态，主循环不会被 Delay_ms 卡住。
 */

typedef enum
{
    BEEP_SM_STOP = 0,      /* 停止，蜂鸣器关 */
    BEEP_SM_SHORT1_ON,     /* 第 1 声短鸣 */
    BEEP_SM_SHORT1_OFF,    /* 第 1 声短鸣后的停顿 */
    BEEP_SM_SHORT2_ON,     /* 第 2 声短鸣 */
    BEEP_SM_SHORT2_OFF,    /* 第 2 声短鸣后的停顿 */
    BEEP_SM_LONG_ON,       /* 长鸣 */
    BEEP_SM_GAP_OFF,       /* 一轮结束后的间隔 */
    BEEP_SM_STATE_NUM      /* 状态数量，内部使用 */
} BeepSMState;

void        BeepSM_Init(void);       /* 初始化并停止 */
void        BeepSM_Start(void);      /* 从“第一声短鸣”开始循环 */
void        BeepSM_Stop(void);       /* 停止并关蜂鸣器 */
void        BeepSM_Update(void);     /* 主循环中周期性调用 */
BeepSMState BeepSM_GetState(void);   /* 调试用：当前状态 */

#endif /* __BEEP_SM_H */
