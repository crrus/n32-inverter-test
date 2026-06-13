/*
 * adc_current_sample.c — ADC 电流/母线电压采样
 * 适配 N32 4路配置：[0]=PA5温度 [1]=PA7母线 [2]=PA6/iW [3]=PB1/iU
 */
#include "adc_current_sample.h"
#include "ADC_int.h"
#include <math.h>

volatile ADC_SampPara_t ADCSampPara = {0};

static int32_t ADC_Current_RawToVoltage_mV(uint16_t adc)
{
    return ((int32_t)adc * ADC_SAMPLE_VREF_MV) / ADC_SAMPLE_FULL_SCALE;
}

static int32_t ADC_Current_Abs32(int32_t value)
{
    return (value >= 0) ? value : -value;
}

static int32_t ADC_Current_Max3(int32_t a, int32_t b, int32_t c)
{
    int32_t max_value = a;
    if (b > max_value) max_value = b;
    if (c > max_value) max_value = c;
    return max_value;
}

/* PA7 -> 实际母线电压, 精简计算 291.6倍*/
static int32_t ADC_BusSampleToBus_mV(int32_t sample_mV)
{
    return (sample_mV * 292) ;
}

static void ADC_Current_OffsetSampleDelay(void)
{
    volatile uint32_t i;
    for (i = 0u; i < 3000u; i++) { __NOP(); }
}

static int32_t ADC_Current_DiffToMilliAmp(int32_t diff, int32_t direction)
{
    return (int32_t)((float)diff * ADC_TO_MA_FACTOR * direction);
}

void ADC_CurrentSample_InitOffset(void)
{
    uint32_t i;
    uint32_t sum_w = 0u, sum_u = 0u;

    for (i = 0u; i < 20u; i++) { ADC_Current_OffsetSampleDelay(); }

    for (i = 0u; i < ADC_CURRENT_OFFSET_AVG_SAMPLES; i++)
    {
        ADC_Current_OffsetSampleDelay();
        sum_w += (uint32_t)ADCConvertedValue[2];  /* PA6 / iW */
        sum_u += (uint32_t)ADCConvertedValue[3];  /* PB1 / iU */
    }

    ADCSampPara.OffsetPhaseW_Curr = (uint16_t)((sum_w + (ADC_CURRENT_OFFSET_AVG_SAMPLES / 2u)) / ADC_CURRENT_OFFSET_AVG_SAMPLES);
    ADCSampPara.OffsetPhaseU_Curr = (uint16_t)((sum_u + (ADC_CURRENT_OFFSET_AVG_SAMPLES / 2u)) / ADC_CURRENT_OFFSET_AVG_SAMPLES);

    ADC_CurrentSample_Update();
}

/*
 * NTC 热敏电阻 ADC -> 温度 (°C)
 * 电路：3.3V → 2.2kΩ → PA5 → NTC(10kΩ@25°C B=3950) → GND
 * R_ntc = 2200 * ADC / (4095 - ADC)  (Ω)
 */
static float NTC_ADC_to_Temperature(uint16_t adc)
{
    float r_ntc, temp_k;
    if (adc >= 4095u) adc = 4094u;           /* 防除零 */
    r_ntc  = 2200.0f * (float)adc / (float)(4095u - adc);  /* Ω */
    temp_k = 1.0f / (1.0f / 298.15f + logf(r_ntc / 10000.0f) / 3950.0f);
    return temp_k - 273.15f;                  /* °C */
}

void ADC_CurrentSample_Update(void)
{
    int32_t diff_w, diff_u, cur_v_mA;
    int32_t abs_w, abs_u, abs_v;
    int32_t bus_sample_mV;

    ADCSampPara.CurW_ADC = ADCConvertedAvg[2];
    ADCSampPara.CurU_ADC = ADCConvertedAvg[3];
    
    /* 母线电压：[1] = PA7 */
    ADCSampPara.BusVoltage_ADC = ADCConvertedAvg[1];              
    bus_sample_mV = ADC_Current_RawToVoltage_mV(ADCSampPara.BusVoltage_ADC);        //采样的得到的电压
    ADCSampPara.BusVoltage_mV = ADC_BusSampleToBus_mV(bus_sample_mV);               
    ADCSampPara.BusVoltage_V = (ADCSampPara.BusVoltage_mV + 500L) / 1000L;          //毫伏变为伏

    /* IPM 温度：[0] = PA5，NTC 10k B=3950 */
    ADCSampPara.IPM_Temperature_C = NTC_ADC_to_Temperature(ADCConvertedAvg[0]);

    diff_w = (int32_t)ADCSampPara.CurW_ADC - (int32_t)ADCSampPara.OffsetPhaseW_Curr;
    diff_u = (int32_t)ADCSampPara.CurU_ADC - (int32_t)ADCSampPara.OffsetPhaseU_Curr;

    ADCSampPara.CurW_mA = ADC_Current_DiffToMilliAmp(diff_w, ADC_CURRENT_W_DIRECTION);
    ADCSampPara.CurU_mA = ADC_Current_DiffToMilliAmp(diff_u, ADC_CURRENT_U_DIRECTION);

    cur_v_mA = -ADCSampPara.CurU_mA - ADCSampPara.CurW_mA;
    abs_w = ADC_Current_Abs32(ADCSampPara.CurW_mA);
    abs_u = ADC_Current_Abs32(ADCSampPara.CurU_mA);
    abs_v = ADC_Current_Abs32(cur_v_mA);

    ADCSampPara.MotorCurrent_mA = ADC_Current_Max3(abs_u, abs_v, abs_w);
}
