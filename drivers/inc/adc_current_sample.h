/*
 * adc_current_sample.h — ADC 电流/母线电压采样
 * 从 STM32 BPQ 移植，适配 N32 4路配置
 *
 * 通道索引：[0]=PA5温度 [1]=PA7母线 [2]=PA6/iW [3]=PB1/iU
 */
#ifndef ADC_CURRENT_SAMPLE_H
#define ADC_CURRENT_SAMPLE_H

#include "main.h"

#define ADC_SAMPLE_VREF_MV              3300L
#define ADC_SAMPLE_FULL_SCALE           4095L

#define ADC_CURRENT_SENSOR_MV_PER_A      67L
#define ADC_CURRENT_MA_PER_ADC_X1000     12030L
#define ADC_CURRENT_GAIN_PERMILLE       1000L
#define ADC_CURRENT_U_DIRECTION         1L
#define ADC_CURRENT_W_DIRECTION         1L
#define ADC_CURRENT_OFFSET_AVG_SAMPLES  1024u
#define ADC_TO_MA_FACTOR 8.06f // 对应上面公式的近似值
typedef struct
{
    uint16_t CurU_ADC;
    uint16_t CurW_ADC;
    uint16_t OffsetPhaseU_Curr;
    uint16_t OffsetPhaseW_Curr;
    int32_t  CurU_mA;
    int32_t  CurW_mA;
    int32_t  MotorCurrent_mA;
    uint16_t BusVoltage_ADC;
    int32_t  BusVoltage_mV;
    int32_t  BusVoltage_V;
    float    IPM_Temperature_C;     /* IPM温度 (°C) */
} ADC_SampPara_t;

extern volatile ADC_SampPara_t ADCSampPara;

void ADC_CurrentSample_InitOffset(void);
void ADC_CurrentSample_Update(void);

#endif
