/*
 * lift_test.h — 升降电机测试 + 运动检测
 * 升2s → 降2s → 停2s 循环，可在运动期间读取状态
 */
#ifndef LIFT_TEST_H
#define LIFT_TEST_H

#include <stdint.h>

typedef enum {
    LIFT_PHASE_UP   = 0,
    LIFT_PHASE_DOWN = 1,
    LIFT_PHASE_STOP = 2
} LiftPhase_t;

void           LiftTest_Init(void);
void           LiftTest_Task500us(uint32_t tick_500us);
LiftPhase_t    LiftTest_GetPhase(void);
uint8_t        LiftTest_IsMoving(void);       /* UP 或 DOWN 阶段返回 1 */
uint32_t       LiftTest_ElapsedTicks(void);   /* 当前阶段已过时间 (500µs tick) */

#endif
