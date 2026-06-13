/*
 * ADC_int.c — ADC + DMA 初始化（N32G430）
 *
 * 4 通道 DMA 循环采样：
 *   [0]=PA5 温度  [1]=PA7 母线电压  [2]=PA6 iW  [3]=PB1 iU
 */

#include "main.h"

__IO uint16_t ADCConvertedValue[20];
__IO uint16_t ADCConvertedAvg[4];  /* 4通道各自10次均值 */

void ADC_init(void)
{
    ADC_InitType ADC_InitStructure;
    DMA_InitType DMA_InitStructure;

    /* DMA 通道1：ADC -> 内存，4 通道循环 */
    DMA_Reset(DMA_CH1);
    DMA_InitStructure.PeriphAddr     = (uint32_t)&ADC->DAT;
    DMA_InitStructure.MemAddr        = (uint32_t)&ADCConvertedValue;
    DMA_InitStructure.Direction      = DMA_DIR_PERIPH_SRC;
    DMA_InitStructure.BufSize        = 20;
    DMA_InitStructure.PeriphInc      = DMA_PERIPH_INC_MODE_DISABLE;
    DMA_InitStructure.MemoryInc      = DMA_MEM_INC_MODE_ENABLE;
    DMA_InitStructure.PeriphDataSize = DMA_PERIPH_DATA_WIDTH_HALFWORD;
    DMA_InitStructure.MemDataSize    = DMA_MEM_DATA_WIDTH_HALFWORD;
    DMA_InitStructure.CircularMode   = DMA_CIRCULAR_MODE_ENABLE;
    DMA_InitStructure.Priority       = DMA_CH_PRIORITY_HIGH;
    DMA_InitStructure.Mem2Mem        = DMA_MEM2MEM_DISABLE;
    DMA_Initializes(DMA_CH1, &DMA_InitStructure);
    DMA_Channel_Request_Remap(DMA_CH1, DMA_REMAP_ADC);

    /* DMA 传输完成中断（40次完成后触发） */
    DMA_Interrupts_Enable(DMA_CH1, DMA_INT_TXC);
    {
        NVIC_InitType nvic;
        nvic.NVIC_IRQChannel                   = DMA_Channel1_IRQn;
        nvic.NVIC_IRQChannelPreemptionPriority = 2u;
        nvic.NVIC_IRQChannelSubPriority        = 0u;
        nvic.NVIC_IRQChannelCmd                = ENABLE;
        NVIC_Initializes(&nvic);
    }

    DMA_Channel_Enable(DMA_CH1);

    /* ADC 初始化：多通道连续扫描，右对齐 */
    ADC_Initializes_Structure(&ADC_InitStructure);
    ADC_InitStructure.MultiChEn      = ENABLE;
    ADC_InitStructure.ContinueConvEn = ENABLE;
    ADC_InitStructure.DatAlign       = ADC_DAT_ALIGN_R;
    ADC_InitStructure.ExtTrigSelect  = ADC_EXT_TRIGCONV_REGULAR_SWSTRRCH;
    ADC_InitStructure.ChsNumber      = ADC_REGULAR_LEN_4;
    ADC_Initializes(&ADC_InitStructure);

    /* 通道采样时间配置（55.5 周期） */
    ADC_Channel_Sample_Time_Config(ADC_Channel_06_PA5, ADC_SAMP_TIME_55CYCLES5);
    ADC_Channel_Sample_Time_Config(ADC_Channel_08_PA7, ADC_SAMP_TIME_55CYCLES5);
    ADC_Channel_Sample_Time_Config(ADC_Channel_07_PA6, ADC_SAMP_TIME_55CYCLES5);
    ADC_Channel_Sample_Time_Config(ADC_Channel_10_PB1, ADC_SAMP_TIME_55CYCLES5);

    /* 规则组转换顺序（对齐原始 N32 工程） */
    ADC_Regular_Sequence_Conversion_Number_Config(ADC_Channel_06_PA5, ADC_REGULAR_NUMBER_1);  /* 温度 */
    ADC_Regular_Sequence_Conversion_Number_Config(ADC_Channel_08_PA7, ADC_REGULAR_NUMBER_2);  /* 母线电压 */
    ADC_Regular_Sequence_Conversion_Number_Config(ADC_Channel_07_PA6, ADC_REGULAR_NUMBER_3);  /* iW */
    ADC_Regular_Sequence_Conversion_Number_Config(ADC_Channel_10_PB1, ADC_REGULAR_NUMBER_4);  /* iU */

    /* 使能 ADC */
    ADC_ON();

    /* 等待 ADC 就绪 */
    while (ADC_Flag_Status_Get(ADC_RD_FLAG, ADC_FLAG_JENDCA, ADC_FLAG_RDY) == RESET);

    /* ADC 校准 */
    ADC_Calibration_Operation(ADC_CALIBRATION_ENABLE);
    while (ADC_Calibration_Operation(ADC_CALIBRATION_STS));

    /* 使能 DMA 传输并启动软件转换 */
    ADC_DMA_Transfer_Enable();
    ADC_Regular_Channels_Software_Conversion_Operation(ADC_EXTRTRIG_SWSTRRCH_ENABLE);
}

/*
 * DMA 传输完成中断：20次采样完成后触发。
 * 4通道 × 5轮，每通道各自求平均。
 */
void DMA_Channel1_IRQHandler(void)
{
    uint32_t sum[4] = {0u, 0u, 0u, 0u};
    uint8_t ch;

    if (DMA_Interrupt_Status_Get(DMA, DMA_CH1_INT_TXC) != RESET)
    {
        /* 1. 关中断、清标志 */
        //DMA_Interrupts_Disable(DMA_CH1, DMA_INT_TXC);
        DMA_Interrupt_Status_Clear(DMA, DMA_CH1_INT_TXC);

        /* 2. 停 ADC DMA，缓冲区不再更新 */
        ADC_DMA_Transfer_Disable();

        /* 3. 计算各通道均值 */
        for (ch = 0u; ch < 4u; ch++)
        {
            uint8_t i;
            for (i = 0u; i < 5u; i++)
            {
                sum[ch] += ADCConvertedValue[ch + i * 4u];
            }
            ADCConvertedAvg[ch] = (uint16_t)((sum[ch] + 2u) / 5u);
        }

        /* 4. 重新开始采集 */
        ADC_DMA_Transfer_Enable();
       // DMA_Interrupts_Enable(DMA_CH1, DMA_INT_TXC);
    }
}
