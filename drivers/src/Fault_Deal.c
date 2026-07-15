/*
 * Fault_Deal.c — 故障保护（N32 移植版）
 *
 * 从 STM32 BPQ 移植，新增过温检测。
 * 检测项：VFO刹车 / 过流 / 过压 / 欠压 / 过温
 * 故障后蜂鸣器鸣叫提示（1~5声）。
 */
#include "main.h"
#include "Fault_Deal.h"
#include "adc_current_sample.h"
#include "vf_motor_start.h"

extern volatile uint8_t g_spwm_run;  /* SPWM 运行状态，来自 main.c */

/* ── 阈值配置 ── */
#define FAULT_OVERCURRENT_mA     15000L    /* 过流：4A */
#define FAULT_OVERVOLTAGE_mV     170000L   /* 过压：55V */
#define FAULT_UNDERVOLTAGE_mV    150000L   /* 欠压：20V */
#define FAULT_OVERTEMP_C         85.0f    /* 过温：85°C */

/* ── 确认次数（500µs 为单位） ── */
#define FAULT_CURRENT_CONFIRM_CNT    40u   /* 20ms */
#define FAULT_VOLTAGE_CONFIRM_CNT   720u   /* 360ms */
#define FAULT_TEMP_CONFIRM_CNT      720u   /* 360ms */

/* 上电抑制窗口：5s，等 IPM VFO 稳定 */
#define FAULT_STARTUP_INHIBIT_TICKS  10000u

/* ── 蜂鸣器节拍 ── */
#define BEEP_ON_TICKS       200u          /* 100ms */
#define BEEP_OFF_TICKS      300u          /* 150ms */
#define BEEP_CYCLE_TICKS    2000u         /* 1s */

/* ── 全局变量 ── */
volatile uint8_t  SimpleFault_Code = SIMPLE_FAULT_NONE;
volatile uint8_t  HardwareVFO_PinState = 1u;
volatile uint32_t HardwareVFO_BreakIrqCount = 0u;
volatile uint8_t  FaultBeep_Count = 0u;
volatile uint8_t  FaultBeep_Index = 0u;
volatile uint8_t  FaultBeep_State = 0u;

/* ── 辅助 ── */
static inline uint8_t Read_VFO_Pin(void)
{
    return (uint8_t)GPIO_Input_Pin_Data_Get(GPIOB, GPIO_PIN_12);
}

static inline void LIFT_OFF(void)
{
    UP_RELAY_OFF();
    DOWN_RELAY_OFF();
}

/* ── 故障总入口 ── */
void Fault_Process(uint32_t tick_500us)
{
    static uint32_t last_tick = 0xFFFFFFFFu;

    if (last_tick == tick_500us) return;
    last_tick = tick_500us;

    if (tick_500us < FAULT_STARTUP_INHIBIT_TICKS) return;

    if (SimpleFault_Code != SIMPLE_FAULT_NONE)
    {
        Fault_Shutdown();
        Fault_BeepTask(tick_500us);
        return;
    }

#if VFO_ENABLE
    Fault_CheckHardwareVFO();
    if (SimpleFault_Code != SIMPLE_FAULT_NONE) { Fault_BeepTask(tick_500us); return; }
#endif

    Fault_CheckRunCurrent();
    if (SimpleFault_Code != SIMPLE_FAULT_NONE) { Fault_BeepTask(tick_500us); return; }

    Fault_CheckOverVoltage();
    if (SimpleFault_Code != SIMPLE_FAULT_NONE) { Fault_BeepTask(tick_500us); return; }

    Fault_CheckUnderVoltage();
    if (SimpleFault_Code != SIMPLE_FAULT_NONE) { Fault_BeepTask(tick_500us); return; }

    Fault_CheckOverTemperature();
    Fault_BeepTask(tick_500us);
}

/* ── 硬件 VFO（PB12 低有效） ── */
void Fault_CheckHardwareVFO(void)
{
    static uint32_t cnt = 0u;
    HardwareVFO_PinState = Read_VFO_Pin();
    if (HardwareVFO_PinState == 0u)
    {
        if (++cnt >= FAULT_CURRENT_CONFIRM_CNT)
        {
            if (SimpleFault_Code == SIMPLE_FAULT_NONE)
                SimpleFault_Code = SIMPLE_FAULT_HARDWARE_VFO;
            Fault_Shutdown();
        }
    }
    else { cnt = 0u;}
}

/* ── 过流 ── */
void Fault_CheckRunCurrent(void)
{
    static uint32_t cnt = 0u;

    if (ADCSampPara.MotorCurrent_mA > FAULT_OVERCURRENT_mA)
    {
        if (++cnt >= FAULT_CURRENT_CONFIRM_CNT)
        {
            if (SimpleFault_Code == SIMPLE_FAULT_NONE)
                SimpleFault_Code = SIMPLE_FAULT_OVER_CURRENT;
            Fault_Shutdown();
        }
    }
    else { cnt = 0u; }
}

/* ── 过压 ── */
void Fault_CheckOverVoltage(void)
{
    static uint16_t cnt = 0u;

    if (ADCSampPara.BusVoltage_mV > FAULT_OVERVOLTAGE_mV)
    {
        if (++cnt >= FAULT_VOLTAGE_CONFIRM_CNT)
        {
            if (SimpleFault_Code == SIMPLE_FAULT_NONE)
                SimpleFault_Code = SIMPLE_FAULT_OVER_VOLTAGE;
            Fault_Shutdown();
        }
    }
    else { cnt = 0u; }
}

/* ── 欠压 ── */
void Fault_CheckUnderVoltage(void)
{
    static uint16_t cnt = 0u;

    /* 电机未运行时不检测欠压 */
    if (g_spwm_run == 0u) { cnt = 0u; return; }

    if (ADCSampPara.BusVoltage_mV < FAULT_UNDERVOLTAGE_mV)
    {
        if (++cnt >= FAULT_VOLTAGE_CONFIRM_CNT)
        {
            if (SimpleFault_Code == SIMPLE_FAULT_NONE)
                SimpleFault_Code = SIMPLE_FAULT_UNDER_VOLTAGE;
            Fault_Shutdown();
        }
    }
    else { cnt = 0u; }
}

/* ── 过温 ── */
void Fault_CheckOverTemperature(void)
{
    static uint16_t cnt = 0u;

    if (ADCSampPara.IPM_Temperature_C > FAULT_OVERTEMP_C)
    {
        if (++cnt >= FAULT_TEMP_CONFIRM_CNT)
        {
            if (SimpleFault_Code == SIMPLE_FAULT_NONE)
                SimpleFault_Code = SIMPLE_FAULT_OVER_TEMP;
            Fault_Shutdown();
        }
    }
    else { cnt = 0u; }
}

/* ── ISR 内紧急停机 ── */
void Fault_LatchHardwareVFO_FromISR(void)
{
    TIM_PWM_Output_Disable(TIM1);
    TIM_Off(TIM1);
    TIM_Compare1_Set(TIM1, PWM_PERIOD / 2u);
    TIM_Compare2_Set(TIM1, PWM_PERIOD / 2u);
    TIM_Compare3_Set(TIM1, PWM_PERIOD / 2u);
    MAIN_RELAY_OFF();
    FAN_OFF();
    LIFT_OFF();
    VF_MotorStart_ForceStopState();

    HardwareVFO_PinState = 0u;
    if (SimpleFault_Code == SIMPLE_FAULT_NONE)
        SimpleFault_Code = SIMPLE_FAULT_HARDWARE_VFO;
}

/* ── 统一停机 ── */
void Fault_Shutdown(void)
{
    TIM_PWM_Output_Disable(TIM1);
    TIM_Off(TIM1);
    TIM_Compare1_Set(TIM1, PWM_PERIOD / 2u);
    TIM_Compare2_Set(TIM1, PWM_PERIOD / 2u);
    TIM_Compare3_Set(TIM1, PWM_PERIOD / 2u);
    MAIN_RELAY_OFF();
    FAN_OFF();
    LIFT_OFF();
    VF_MotorStart_ForceStopState();
}

/* ── 清除故障 ── */
void Fault_ClearByStopCommand(void)
{
    /* 轻量停止：不动主继电器，仅断方向/风扇/清故障 */
    TIM_Flag_Clear(TIM1, TIM_FLAG_BREAK | TIM_FLAG_UPDATE);
    TIM_Interrupt_Status_Clear(TIM1, TIM_INT_BREAK | TIM_INT_UPDATE);
    LIFT_OFF();
    VF_MotorStart_ForceStopState();
    HardwareVFO_PinState = Read_VFO_Pin();
    SimpleFault_Code = SIMPLE_FAULT_NONE;
    FaultBeep_Count = 0u; FaultBeep_Index = 0u; FaultBeep_State = 0u;
    BUZZER_OFF();
}

/* ── 蜂鸣器故障码提示 ── */
static uint8_t Fault_GetBeepCount(uint8_t code)
{
    switch (code)
    {
        case SIMPLE_FAULT_HARDWARE_VFO:  return 1u;
        case SIMPLE_FAULT_OVER_VOLTAGE:  return 2u;
        case SIMPLE_FAULT_OVER_CURRENT:  return 3u;
        case SIMPLE_FAULT_UNDER_VOLTAGE: return 4u;
        case SIMPLE_FAULT_OVER_TEMP:     return 5u;
        default:                         return 0u;
    }
}

void Fault_BeepTask(uint32_t tick_500us)
{
    static uint8_t  last_code = 0xFFu;
    static uint32_t next_tick = 0u;
    uint8_t beep_count;

    if (SimpleFault_Code == SIMPLE_FAULT_NONE)
    {
        BUZZER_OFF();
        FaultBeep_Count = 0u; FaultBeep_Index = 0u; FaultBeep_State = 0u;
        last_code = SIMPLE_FAULT_NONE;
        next_tick = tick_500us;
        return;
    }

    beep_count = Fault_GetBeepCount(SimpleFault_Code);
    if (beep_count == 0u) { BUZZER_OFF(); return; }

    if (last_code != SimpleFault_Code)
    {
        last_code = SimpleFault_Code;
        FaultBeep_Count = beep_count;
        FaultBeep_Index = 0u; FaultBeep_State = 0u;
        next_tick = tick_500us;
        BUZZER_OFF();
    }

    if ((int32_t)(tick_500us - next_tick) < 0) return;

    switch (FaultBeep_State)
    {
        case 0u:  BUZZER_ON();  FaultBeep_State = 1u; next_tick = tick_500us + BEEP_ON_TICKS;   break;
        case 1u:  BUZZER_OFF(); FaultBeep_Index++;
                  if (FaultBeep_Index >= FaultBeep_Count)
                  { FaultBeep_Index = 0u; FaultBeep_State = 3u; next_tick = tick_500us + BEEP_CYCLE_TICKS; }
                  else { FaultBeep_State = 2u; next_tick = tick_500us + BEEP_OFF_TICKS; }
                  break;
        case 2u:  BUZZER_ON();  FaultBeep_State = 1u; next_tick = tick_500us + BEEP_ON_TICKS;   break;
        default:  FaultBeep_Index = 0u; BUZZER_ON(); FaultBeep_State = 1u; next_tick = tick_500us + BEEP_ON_TICKS; break;
    }
}
