/*
 * Fault_Deal.h — 故障保护（N32 移植版）
 * 过流 / 过压 / 欠压 / 过温 / VFO刹车
 */
#ifndef FAULT_DEAL_H
#define FAULT_DEAL_H

#include "main.h"

#define VFO_ENABLE  1   /* 1=开VFO刹车  0=关 */

typedef enum
{
    SIMPLE_FAULT_NONE           = 0u,
    SIMPLE_FAULT_OVER_CURRENT   = 1u,
    SIMPLE_FAULT_OVER_VOLTAGE   = 2u,
    SIMPLE_FAULT_HARDWARE_VFO   = 3u,
    SIMPLE_FAULT_UNDER_VOLTAGE  = 4u,
    SIMPLE_FAULT_OVER_TEMP      = 5u
} SimpleFaultCode;

extern volatile uint8_t  SimpleFault_Code;
extern volatile uint8_t  HardwareVFO_PinState;
extern volatile uint32_t HardwareVFO_BreakIrqCount;
extern volatile uint8_t  FaultBeep_Count;
extern volatile uint8_t  FaultBeep_Index;
extern volatile uint8_t  FaultBeep_State;

void Fault_Process(uint32_t tick_500us);
void Fault_CheckHardwareVFO(void);
void Fault_CheckRunCurrent(void);
void Fault_CheckOverVoltage(void);
void Fault_CheckUnderVoltage(void);
void Fault_CheckOverTemperature(void);
void Fault_LatchHardwareVFO_FromISR(void);
void Fault_Shutdown(void);
void Fault_ClearByStopCommand(void);
void Fault_BeepTask(uint32_t tick_500us);

#endif
