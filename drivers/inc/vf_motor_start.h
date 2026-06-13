/*
 * vf_motor_start.h — V/F 开环 SPWM
 * 从 STM32 BPQ_v1.1.0 移植
 */
#ifndef VF_MOTOR_START_H
#define VF_MOTOR_START_H

#include <stdint.h>

/* 频率范围 */
#define VF_CMD_MIN_FREQ_Q8        (2u  * 256u)
#define VF_CMD_MAX_FREQ_Q8        (50u * 256u)

/* 斜坡 */
#define VF_RAMP_DIVIDER           64u
#define VF_FREQ_RAMP_STEP_Q8      1u
#define VF_START_FREQ_Q8          (5u * 256u)

/* V/F 幅值曲线 — 已按 PWM_PERIOD(×1.777) 和 母线电压 60→160V(×0.375) 缩放, 合系数≈0.667 */
#define VF_BASE_FREQ_Q8           (50u * 256u)
#define VF_MAX_DEPTH              733u   /* 1100×4879/2745×60/160 */

#define VF_BOOST_5HZ              413u   /* 620×0.667 */
#define VF_BOOST_10HZ             449u   /* 673×0.667 */
#define VF_BOOST_15HZ             504u   /* 756×0.667 */
#define VF_BOOST_20HZ             477u   /* 716×0.667 */

/* 母线补偿 */
#define VF_BUS_COMP_ENABLE        1u
#define VF_BUS_COMP_MIN_MV        30000L
#define VF_BUS_COMP_MAX_MV        400000L

/* CCR 安全裕量 */
#define VF_CCR_MIN_TICKS          200u
#define VF_CCR_MAX_MARGIN_TICKS   200u

/* 软启动 */
#define VF_AMP_SOFT_START_ENABLE  1u
#define VF_AMP_RAMP_DIVIDER       128u

#ifdef __cplusplus
extern "C" {
#endif

void     VF_MotorStart_ForceStopState(void);
uint8_t  VF_MotorStart_StartFreqQ8(uint16_t target_freq_q8);
void     VF_MotorStart_Stop(void);
void     VF_MotorStart_OnPwmUpdateISR(void);
void     VF_MotorStart_Task500us(uint32_t tick_500us);
uint8_t  VF_MotorStart_IsRunning(void);
uint16_t VF_MotorStart_GetFreqQ8(void);
uint16_t VF_MotorStart_GetTargetFreqQ8(void);
uint16_t VF_MotorStart_GetAmpScaleQ8(void);

#ifdef __cplusplus
}
#endif

#endif
