/*
 * ADC_int.h — ADC + DMA 配置头文件（N32G430）
 *
 * 4 通道 DMA 循环采样：
 *   [0]=PA5 温度, [1]=PA7 母线电压, [2]=PA6 iW, [3]=PB1 iU
 */

#ifndef __ADC_INT_H__
#define __ADC_INT_H__

#include "main.h"

extern __IO uint16_t ADCConvertedValue[20];
extern __IO uint16_t ADCConvertedAvg[4];  /* 4通道各自10次均值 */

void ADC_init(void);

#endif /* __ADC_INT_H__ */
