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

/* 串口启动命令的目标运行频率（之前是满速 50Hz，现改为 15Hz）*/
#define VF_CMD_RUN_FREQ_Q8        (15u * 256u)

/* 停机时频率斜坡降到此值后才真正切断 PWM（=0 表示降到 0Hz 再断，最平滑）*/
#define VF_STOP_TARGET_FREQ_Q8    0u

/* 斜坡 */
#define VF_RAMP_DIVIDER           64u
#define VF_FREQ_RAMP_STEP_Q8      1u
#define VF_START_FREQ_Q8          (5u * 256u)

/* V/F 幅值曲线 — 已按 PWM_PERIOD(×1.777) 和 母线电压 60→160V(×0.375) 缩放, 合系数≈0.667 */
#define VF_BASE_FREQ_Q8           (50u * 256u)
#define VF_MAX_DEPTH              733u   /* 1100×4879/2745×60/160 */

/* 低频转矩提升(IR 补偿)
 * 原值(413/449/504/477)是为"快速升到 50Hz、低频一闪而过"调的,在 15~20Hz 最高。
 * 现在要长期停在 15Hz,过大的 boost 会过励磁(V/Hz≈50Hz 的 3 倍)→ 过流 / 拉垮母线 → 报警。
 * 改为随频率递减的小幅补偿,使 15Hz 总深度≈linear(220)+boost(80)=300(接近正常 V/Hz),
 * 同时保留一点起步转矩。注:以下是估算起点,请结合调试行 Imax 实测微调。 */
#define VF_BOOST_5HZ              120u   /* 5Hz : 73 +120 = 193 */
#define VF_BOOST_10HZ            100u   /* 10Hz: 147+100 = 247 */
#define VF_BOOST_15HZ             80u   /* 15Hz: 220+ 80 = 300 */
#define VF_BOOST_20HZ             55u   /* 20Hz: 293+ 55 = 348 */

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
void     VF_MotorStart_Stop(void);          /* 立即硬停（故障用）*/
void     VF_MotorStart_RequestStop(void);   /* 斜坡缓降到 0Hz 再停（正常停机用）*/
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
