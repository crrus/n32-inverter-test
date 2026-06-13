/*
 * lift_test.c — 升降电机测试 + 运动检测
 * 循环：UP(2s) → DOWN(2s) → STOP(2s)
 * 可在任意时刻查询当前阶段和已用时间
 */
#include "main.h"
#include "lift_test.h"

extern volatile uint32_t g_systick_500us;

#define PHASE_TICKS  4000u   /* 2s @ 500µs */

static LiftPhase_t    s_phase       = LIFT_PHASE_UP;
static uint32_t       s_phase_start = 0u;

void LiftTest_Init(void)
{
    s_phase       = LIFT_PHASE_UP;
    s_phase_start = 0u;
    UP_RELAY_OFF();
    DOWN_RELAY_OFF();
}

void LiftTest_Task500us(uint32_t tick_500us)
{
    uint32_t elapsed;

    if ((int32_t)(tick_500us - s_phase_start) < 0) return;
    elapsed = tick_500us - s_phase_start;

    if (elapsed < PHASE_TICKS) return;

    /* 切换到下一阶段 */
    switch (s_phase)
    {
        case LIFT_PHASE_UP:
            s_phase = LIFT_PHASE_DOWN;
            UP_RELAY_OFF();
            DOWN_RELAY_ON();
            break;
        case LIFT_PHASE_DOWN:
            s_phase = LIFT_PHASE_STOP;
            UP_RELAY_OFF();
            DOWN_RELAY_OFF();
            break;
        default: /* STOP */
            s_phase = LIFT_PHASE_UP;
            UP_RELAY_ON();
            DOWN_RELAY_OFF();
            break;
    }
    s_phase_start = tick_500us;
}

LiftPhase_t LiftTest_GetPhase(void)
{
    return s_phase;
}

uint8_t LiftTest_IsMoving(void)
{
    return (s_phase == LIFT_PHASE_UP || s_phase == LIFT_PHASE_DOWN) ? 1u : 0u;
}

uint32_t LiftTest_ElapsedTicks(void)
{
    uint32_t now = g_systick_500us;
    return ((int32_t)(now - s_phase_start) >= 0) ? (now - s_phase_start) : 0u;
}
