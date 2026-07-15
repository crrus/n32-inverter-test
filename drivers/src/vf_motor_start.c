/*
 * vf_motor_start.c — V/F 开环 SPWM 电机控制
 * 从 STM32 BPQ_v1.1.0 移植，适配 N32 SDK
 */
#include "main.h"
#include "vf_motor_start.h"
#include "adc_current_sample.h"

/* 512 点半周期正弦表 */
static const uint8_t g_sin_table_half[512] = {
    0x00u, 0x02u, 0x03u, 0x05u, 0x06u, 0x08u, 0x09u, 0x0Bu, 0x0Du, 0x0Eu, 0x10u, 0x11u, 0x13u, 0x14u, 0x16u, 0x17u,
    0x19u, 0x1Bu, 0x1Cu, 0x1Eu, 0x1Fu, 0x21u, 0x22u, 0x24u, 0x25u, 0x27u, 0x29u, 0x2Au, 0x2Cu, 0x2Du, 0x2Fu, 0x30u,
    0x32u, 0x33u, 0x35u, 0x36u, 0x38u, 0x3Au, 0x3Bu, 0x3Du, 0x3Eu, 0x40u, 0x41u, 0x43u, 0x44u, 0x46u, 0x47u, 0x49u,
    0x4Au, 0x4Cu, 0x4Du, 0x4Fu, 0x50u, 0x52u, 0x53u, 0x55u, 0x56u, 0x58u, 0x59u, 0x5Au, 0x5Cu, 0x5Du, 0x5Fu, 0x60u,
    0x62u, 0x63u, 0x65u, 0x66u, 0x68u, 0x69u, 0x6Au, 0x6Cu, 0x6Du, 0x6Fu, 0x70u, 0x71u, 0x73u, 0x74u, 0x76u, 0x77u,
    0x78u, 0x7Au, 0x7Bu, 0x7Du, 0x7Eu, 0x7Fu, 0x81u, 0x82u, 0x83u, 0x85u, 0x86u, 0x87u, 0x89u, 0x8Au, 0x8Bu, 0x8Du,
    0x8Eu, 0x8Fu, 0x91u, 0x92u, 0x93u, 0x94u, 0x96u, 0x97u, 0x98u, 0x99u, 0x9Bu, 0x9Cu, 0x9Du, 0x9Eu, 0xA0u, 0xA1u,
    0xA2u, 0xA3u, 0xA4u, 0xA6u, 0xA7u, 0xA8u, 0xA9u, 0xAAu, 0xACu, 0xADu, 0xAEu, 0xAFu, 0xB0u, 0xB1u, 0xB2u, 0xB3u,
    0xB5u, 0xB6u, 0xB7u, 0xB8u, 0xB9u, 0xBAu, 0xBBu, 0xBCu, 0xBDu, 0xBEu, 0xBFu, 0xC0u, 0xC1u, 0xC2u, 0xC3u, 0xC4u,
    0xC5u, 0xC6u, 0xC7u, 0xC8u, 0xC9u, 0xCAu, 0xCBu, 0xCCu, 0xCDu, 0xCEu, 0xCFu, 0xD0u, 0xD1u, 0xD2u, 0xD3u, 0xD3u,
    0xD4u, 0xD5u, 0xD6u, 0xD7u, 0xD8u, 0xD9u, 0xD9u, 0xDAu, 0xDBu, 0xDCu, 0xDDu, 0xDDu, 0xDEu, 0xDFu, 0xE0u, 0xE0u,
    0xE1u, 0xE2u, 0xE3u, 0xE3u, 0xE4u, 0xE5u, 0xE5u, 0xE6u, 0xE7u, 0xE7u, 0xE8u, 0xE9u, 0xE9u, 0xEAu, 0xEBu, 0xEBu,
    0xECu, 0xECu, 0xEDu, 0xEEu, 0xEEu, 0xEFu, 0xEFu, 0xF0u, 0xF0u, 0xF1u, 0xF1u, 0xF2u, 0xF2u, 0xF3u, 0xF3u, 0xF4u,
    0xF4u, 0xF5u, 0xF5u, 0xF6u, 0xF6u, 0xF6u, 0xF7u, 0xF7u, 0xF8u, 0xF8u, 0xF8u, 0xF9u, 0xF9u, 0xF9u, 0xFAu, 0xFAu,
    0xFAu, 0xFBu, 0xFBu, 0xFBu, 0xFBu, 0xFCu, 0xFCu, 0xFCu, 0xFCu, 0xFDu, 0xFDu, 0xFDu, 0xFDu, 0xFDu, 0xFEu, 0xFEu,
    0xFEu, 0xFEu, 0xFEu, 0xFEu, 0xFEu, 0xFEu, 0xFFu, 0xFFu, 0xFFu, 0xFFu, 0xFFu, 0xFFu, 0xFFu, 0xFFu, 0xFFu, 0xFFu,
    0xFFu, 0xFFu, 0xFFu, 0xFFu, 0xFFu, 0xFFu, 0xFFu, 0xFFu, 0xFFu, 0xFFu, 0xFEu, 0xFEu, 0xFEu, 0xFEu, 0xFEu, 0xFEu,
    0xFEu, 0xFEu, 0xFDu, 0xFDu, 0xFDu, 0xFDu, 0xFDu, 0xFCu, 0xFCu, 0xFCu, 0xFCu, 0xFBu, 0xFBu, 0xFBu, 0xFBu, 0xFAu,
    0xFAu, 0xFAu, 0xF9u, 0xF9u, 0xF9u, 0xF8u, 0xF8u, 0xF8u, 0xF7u, 0xF7u, 0xF6u, 0xF6u, 0xF6u, 0xF5u, 0xF5u, 0xF4u,
    0xF4u, 0xF3u, 0xF3u, 0xF2u, 0xF2u, 0xF1u, 0xF1u, 0xF0u, 0xF0u, 0xEFu, 0xEFu, 0xEEu, 0xEEu, 0xEDu, 0xECu, 0xECu,
    0xEBu, 0xEBu, 0xEAu, 0xE9u, 0xE9u, 0xE8u, 0xE7u, 0xE7u, 0xE6u, 0xE5u, 0xE5u, 0xE4u, 0xE3u, 0xE3u, 0xE2u, 0xE1u,
    0xE0u, 0xE0u, 0xDFu, 0xDEu, 0xDDu, 0xDDu, 0xDCu, 0xDBu, 0xDAu, 0xD9u, 0xD9u, 0xD8u, 0xD7u, 0xD6u, 0xD5u, 0xD4u,
    0xD3u, 0xD3u, 0xD2u, 0xD1u, 0xD0u, 0xCFu, 0xCEu, 0xCDu, 0xCCu, 0xCBu, 0xCAu, 0xC9u, 0xC8u, 0xC7u, 0xC6u, 0xC5u,
    0xC4u, 0xC3u, 0xC2u, 0xC1u, 0xC0u, 0xBFu, 0xBEu, 0xBDu, 0xBCu, 0xBBu, 0xBAu, 0xB9u, 0xB8u, 0xB7u, 0xB6u, 0xB5u,
    0xB3u, 0xB2u, 0xB1u, 0xB0u, 0xAFu, 0xAEu, 0xADu, 0xACu, 0xAAu, 0xA9u, 0xA8u, 0xA7u, 0xA6u, 0xA4u, 0xA3u, 0xA2u,
    0xA1u, 0xA0u, 0x9Eu, 0x9Du, 0x9Cu, 0x9Bu, 0x99u, 0x98u, 0x97u, 0x96u, 0x94u, 0x93u, 0x92u, 0x91u, 0x8Fu, 0x8Eu,
    0x8Du, 0x8Bu, 0x8Au, 0x89u, 0x87u, 0x86u, 0x85u, 0x83u, 0x82u, 0x81u, 0x7Fu, 0x7Eu, 0x7Du, 0x7Bu, 0x7Au, 0x78u,
    0x77u, 0x76u, 0x74u, 0x73u, 0x71u, 0x70u, 0x6Fu, 0x6Du, 0x6Cu, 0x6Au, 0x69u, 0x68u, 0x66u, 0x65u, 0x63u, 0x62u,
    0x60u, 0x5Fu, 0x5Du, 0x5Cu, 0x5Au, 0x59u, 0x58u, 0x56u, 0x55u, 0x53u, 0x52u, 0x50u, 0x4Fu, 0x4Du, 0x4Cu, 0x4Au,
    0x49u, 0x47u, 0x46u, 0x44u, 0x43u, 0x41u, 0x40u, 0x3Eu, 0x3Du, 0x3Bu, 0x3Au, 0x38u, 0x36u, 0x35u, 0x33u, 0x32u,
    0x30u, 0x2Fu, 0x2Du, 0x2Cu, 0x2Au, 0x29u, 0x27u, 0x25u, 0x24u, 0x22u, 0x21u, 0x1Fu, 0x1Eu, 0x1Cu, 0x1Bu, 0x19u,
    0x17u, 0x16u, 0x14u, 0x13u, 0x11u, 0x10u, 0x0Eu, 0x0Du, 0x0Bu, 0x09u, 0x08u, 0x06u, 0x05u, 0x03u, 0x02u, 0x00u
};

/* 运行状态 */
static volatile uint8_t  g_vf_run         = 0u;
static volatile uint8_t  g_vf_stopping    = 0u;   /* 1=正在斜坡缓降停机 */
static volatile uint16_t g_target_freq_q8 = 0u;
static volatile uint16_t g_cur_freq_q8    = 0u;
static volatile uint32_t g_phase_acc      = 0u;
static volatile uint32_t g_phase_inc      = 0u;
static volatile uint16_t g_ramp_cnt       = 0u;
static volatile uint16_t g_amp_scale_q8   = 0u;
static volatile uint16_t g_amp_ramp_cnt   = 0u;
static volatile int32_t  g_bus_ref_mv     = 0;
static volatile int32_t  g_bus_avg_mv     = 0;

/* ── 工具函数 ── */

static inline int32_t clamp_bus_mv(int32_t bus_mv)
{
    if (bus_mv < VF_BUS_COMP_MIN_MV) return VF_BUS_COMP_MIN_MV;
    if (bus_mv > VF_BUS_COMP_MAX_MV) return VF_BUS_COMP_MAX_MV;
    return bus_mv;
}

static inline uint16_t pwm_center_ticks(void)
{
    return (uint16_t)(PWM_PERIOD / 2u);
}

static uint16_t pwm_depth_limit_ticks(void)
{
    uint16_t center    = pwm_center_ticks();
    uint16_t low_room  = (center > (uint16_t)VF_CCR_MIN_TICKS) ? (uint16_t)(center - (uint16_t)VF_CCR_MIN_TICKS) : 0u;
    uint16_t high_room = ((uint16_t)(PWM_PERIOD - (uint16_t)VF_CCR_MAX_MARGIN_TICKS) > center) ? (uint16_t)((uint16_t)(PWM_PERIOD - (uint16_t)VF_CCR_MAX_MARGIN_TICKS) - center) : 0u;
    return (low_room < high_room) ? low_room : high_room;
}

static inline uint16_t clamp_ccr(int32_t v)
{
    if (v < (int32_t)VF_CCR_MIN_TICKS) return (uint16_t)VF_CCR_MIN_TICKS;
    if (v > (int32_t)(PWM_PERIOD - (uint16_t)VF_CCR_MAX_MARGIN_TICKS)) return (uint16_t)(PWM_PERIOD - (uint16_t)VF_CCR_MAX_MARGIN_TICKS);
    return (uint16_t)v;
}

static inline int32_t mul_div255_round(int16_t value, uint32_t scale)
{
    int32_t product = (int32_t)value * (int32_t)scale;
    if (product >= 0) return (product + 127L) / 255L;
    return -(((-product) + 127L) / 255L);
}

static int16_t wave_lookup(uint32_t phase32)
{
    uint16_t phase16  = (uint16_t)(phase32 >> 16);
    uint8_t  negative = ((phase16 & 0x8000u) != 0u) ? 1u : 0u;
    uint16_t half_idx = (uint16_t)((phase16 & 0x7FFFu) >> 6);
    uint8_t  mag      = g_sin_table_half[half_idx];
    return (negative != 0u) ? -(int16_t)mag : (int16_t)mag;
}

/* V/F 幅值曲线 */
static uint16_t get_base_depth(uint16_t freq_q8)
{
    uint32_t depth_linear, boost = 0u, total;
    uint16_t depth_limit;

    if (freq_q8 == 0u) return 0u;

    if (freq_q8 >= (uint16_t)VF_BASE_FREQ_Q8)
        depth_linear = VF_MAX_DEPTH;
    else
        depth_linear = ((uint32_t)freq_q8 * (uint32_t)VF_MAX_DEPTH + ((uint32_t)VF_BASE_FREQ_Q8 / 2u)) / (uint32_t)VF_BASE_FREQ_Q8;

    if (freq_q8 <= (5u * 256u))
        boost = ((uint32_t)VF_BOOST_5HZ * freq_q8 + (5u*256u/2u)) / (5u*256u);
    else if (freq_q8 <= (10u * 256u)) {
        uint32_t t = (uint32_t)freq_q8 - (5u*256u);
        if (VF_BOOST_10HZ >= VF_BOOST_5HZ) boost = VF_BOOST_5HZ + (uint32_t)(VF_BOOST_10HZ-VF_BOOST_5HZ)*t/(5u*256u);
        else { uint32_t d=(uint32_t)(VF_BOOST_5HZ-VF_BOOST_10HZ)*t/(5u*256u); boost=(d<VF_BOOST_5HZ)?(VF_BOOST_5HZ-d):0u; }
    } else if (freq_q8 <= (15u * 256u)) {
        uint32_t t = (uint32_t)freq_q8 - (10u*256u);
        if (VF_BOOST_15HZ >= VF_BOOST_10HZ) boost = VF_BOOST_10HZ + (uint32_t)(VF_BOOST_15HZ-VF_BOOST_10HZ)*t/(5u*256u);
        else { uint32_t d=(uint32_t)(VF_BOOST_10HZ-VF_BOOST_15HZ)*t/(5u*256u); boost=(d<VF_BOOST_10HZ)?(VF_BOOST_10HZ-d):0u; }
    } else if (freq_q8 <= (20u * 256u)) {
        uint32_t t = (uint32_t)freq_q8 - (15u*256u);
        if (VF_BOOST_20HZ >= VF_BOOST_15HZ) boost = VF_BOOST_15HZ + (uint32_t)(VF_BOOST_20HZ-VF_BOOST_15HZ)*t/(5u*256u);
        else { uint32_t d=(uint32_t)(VF_BOOST_15HZ-VF_BOOST_20HZ)*t/(5u*256u); boost=(d<VF_BOOST_15HZ)?(VF_BOOST_15HZ-d):0u; }
    } else if (freq_q8 <= (50u * 256u)) {
        if (VF_BOOST_20HZ > 0u) {
            uint32_t t=(uint32_t)freq_q8-(20u*256u);
            uint32_t d=(uint32_t)VF_BOOST_20HZ*t/(30u*256u);
            boost=(d<VF_BOOST_20HZ)?(VF_BOOST_20HZ-d):0u;
        }
    }
    total = depth_linear + boost;
    depth_limit = pwm_depth_limit_ticks();
    if (total > (uint32_t)depth_limit) total = (uint32_t)depth_limit;
    return (uint16_t)total;
}

/* 母线电压补偿 */
static uint16_t apply_bus_comp(uint16_t depth_raw)
{
#if (VF_BUS_COMP_ENABLE != 0u)
    int32_t bus_now;
    uint32_t depth_comp;
    uint16_t depth_limit;

    if (g_bus_ref_mv <= 0) return depth_raw;
    bus_now = g_bus_avg_mv;
    if (bus_now <= 0) return depth_raw;
    bus_now = clamp_bus_mv(bus_now);

    depth_comp = ((uint32_t)depth_raw * (uint32_t)g_bus_ref_mv + (uint32_t)(bus_now / 2L)) / (uint32_t)bus_now;
    depth_limit = pwm_depth_limit_ticks();
    if (depth_comp > (uint32_t)depth_limit) depth_comp = (uint32_t)depth_limit;
    return (uint16_t)depth_comp;
#else
    return depth_raw;
#endif
}

static void update_phase_inc(void)
{
    g_phase_inc = (uint32_t)(((uint64_t)g_cur_freq_q8 << 24) / (uint32_t)PWM_FREQ);
}

static void write_pwm(uint32_t phase)
{
    int16_t wave_u, wave_v, wave_w;
    uint16_t depth_raw;
    uint32_t depth;
    int32_t center;
    uint16_t ccr1, ccr2, ccr3;

    wave_u = wave_lookup(phase);
    wave_v = wave_lookup(phase - 0x55555555uL);
    wave_w = wave_lookup(phase + 0x55555555uL);

    depth_raw = get_base_depth(g_cur_freq_q8);
    depth     = (uint32_t)apply_bus_comp(depth_raw);

#if (VF_AMP_SOFT_START_ENABLE != 0u)
    depth = (depth * (uint32_t)g_amp_scale_q8 + 128u) >> 8;
#endif

    center = (int32_t)pwm_center_ticks();

    ccr1 = clamp_ccr(center + mul_div255_round(wave_u, depth));
    ccr2 = clamp_ccr(center + mul_div255_round(wave_v, depth));
    ccr3 = clamp_ccr(center + mul_div255_round(wave_w, depth));

    TIM_Compare1_Set(TIM1, ccr1);
    TIM_Compare2_Set(TIM1, ccr2);
    TIM_Compare3_Set(TIM1, ccr3);
}

/* ── 对外接口 ── */

void VF_MotorStart_ForceStopState(void)
{
    g_vf_run = 0u; g_vf_stopping = 0u; g_target_freq_q8 = 0u; g_cur_freq_q8 = 0u;
    g_phase_acc = 0u; g_phase_inc = 0u; g_ramp_cnt = 0u;
    g_amp_scale_q8 = 0u; g_amp_ramp_cnt = 0u;
    g_bus_ref_mv = 0; g_bus_avg_mv = 0;
}

uint8_t VF_MotorStart_StartFreqQ8(uint16_t target_freq_q8)
{
    int32_t bus_snap;

    if (target_freq_q8 < (uint16_t)VF_CMD_MIN_FREQ_Q8) target_freq_q8 = VF_CMD_MIN_FREQ_Q8;
    if (target_freq_q8 > (uint16_t)VF_CMD_MAX_FREQ_Q8) target_freq_q8 = VF_CMD_MAX_FREQ_Q8;

    g_vf_stopping = 0u;   /* 收到启动命令则取消正在进行的缓降停机 */

    if (g_vf_run == 0u)
    {
        g_target_freq_q8 = target_freq_q8;
        g_amp_scale_q8 = 0u; g_amp_ramp_cnt = 0u;
        g_phase_acc = 0u; g_ramp_cnt = 0u;
        g_cur_freq_q8 = (target_freq_q8 < (uint16_t)VF_START_FREQ_Q8) ? target_freq_q8 : (uint16_t)VF_START_FREQ_Q8;

        bus_snap = clamp_bus_mv(ADCSampPara.BusVoltage_mV);
        g_bus_ref_mv = bus_snap;
        g_bus_avg_mv = bus_snap;

        update_phase_inc();
        write_pwm(0u);

        MAIN_RELAY_ON();
        FAN_ON();
        TIM_Flag_Clear(TIM1, TIM_FLAG_BREAK | TIM_FLAG_UPDATE);
        TIM_Interrupt_Status_Clear(TIM1, TIM_INT_BREAK | TIM_INT_UPDATE);
        TIM_On(TIM1);
        TIM_PWM_Output_Enable(TIM1);
        g_vf_run = 1u;
    }
    else
    {
        g_target_freq_q8 = target_freq_q8;
    }
    return 1u;
}

void VF_MotorStart_Stop(void)
{
    uint16_t center = pwm_center_ticks();
    TIM_PWM_Output_Disable(TIM1);
    TIM_Off(TIM1);
    TIM_Compare1_Set(TIM1, center);
    TIM_Compare2_Set(TIM1, center);
    TIM_Compare3_Set(TIM1, center);
    FAN_OFF();
    VF_MotorStart_ForceStopState();
}

/* 正常停机：不直接断 PWM，而是把目标频率设为 0，靠 ISR 里的降频斜坡
 * 缓慢把当前频率拉到 0Hz，到底后再真正切断，避免直接断电导致电机抖动。 */
void VF_MotorStart_RequestStop(void)
{
    if (g_vf_run == 0u)
    {
        VF_MotorStart_Stop();   /* 本就没在转，直接确保硬件关闭/状态复位 */
        return;
    }
    g_target_freq_q8 = (uint16_t)VF_STOP_TARGET_FREQ_Q8;
    g_vf_stopping    = 1u;
}

void VF_MotorStart_OnPwmUpdateISR(void)
{
    if (g_vf_run == 0u) return;

#if (VF_AMP_SOFT_START_ENABLE != 0u)
    if (g_amp_scale_q8 < 256u)
    {
        if (++g_amp_ramp_cnt >= (uint16_t)VF_AMP_RAMP_DIVIDER) { g_amp_ramp_cnt = 0u; g_amp_scale_q8++; }
    }
#endif

    if (++g_ramp_cnt >= (uint16_t)VF_RAMP_DIVIDER)
    {
        g_ramp_cnt = 0u;
        if (g_cur_freq_q8 < g_target_freq_q8)
        {
            g_cur_freq_q8 += (uint16_t)VF_FREQ_RAMP_STEP_Q8;
            if (g_cur_freq_q8 > g_target_freq_q8) g_cur_freq_q8 = g_target_freq_q8;
            update_phase_inc();
        }
        else if (g_cur_freq_q8 > g_target_freq_q8)
        {
            if ((g_cur_freq_q8 - g_target_freq_q8) <= (uint16_t)VF_FREQ_RAMP_STEP_Q8) g_cur_freq_q8 = g_target_freq_q8;
            else g_cur_freq_q8 -= (uint16_t)VF_FREQ_RAMP_STEP_Q8;
            update_phase_inc();
        }
    }

    /* 缓降停机：频率已降到目标(0Hz)，此时再真正切断 PWM，电机平滑停下 */
    if ((g_vf_stopping != 0u) && (g_cur_freq_q8 <= (uint16_t)VF_STOP_TARGET_FREQ_Q8))
    {
        VF_MotorStart_Stop();   /* 关 PWM/定时器/风扇 + 复位 V/F 状态 */
        return;
    }

    g_phase_acc += g_phase_inc;
    write_pwm(g_phase_acc);
}

void VF_MotorStart_Task500us(uint32_t tick_500us)
{
    static int32_t  s_accum = 0;
    static uint8_t  s_count = 0u;
    static uint32_t s_last_tick = 0xFFFFFFFFu;

    if (s_last_tick == tick_500us) return;
    s_last_tick = tick_500us;

    s_accum += ADCSampPara.BusVoltage_mV;
    s_count++;
    if (s_count >= 32u)
    {
        int32_t avg = (s_accum + 16) / 32;
        avg = clamp_bus_mv(avg);
        g_bus_avg_mv = avg;
        s_accum = 0; s_count = 0u;
    }
}

uint8_t  VF_MotorStart_IsRunning(void)       { return g_vf_run; }
uint16_t VF_MotorStart_GetFreqQ8(void)       { return g_cur_freq_q8; }
uint16_t VF_MotorStart_GetTargetFreqQ8(void) { return g_target_freq_q8; }
uint16_t VF_MotorStart_GetAmpScaleQ8(void)   { return g_amp_scale_q8; }
