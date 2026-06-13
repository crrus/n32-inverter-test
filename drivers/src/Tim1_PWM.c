#include "main.h"


uint16_t TimerPeriod   = 0;
uint16_t Channel1Pulse = 0, Channel2Pulse = 0, Channel3Pulse = 0, channel4Pulse = 0;
uint32_t TIM1ClockFrequency = 0;
static OCInitType TIM_OCInitStructure;
static TIM_TimeBaseInitType TIM_TimeBaseStructure;
static TIM_BDTRInitType TIM_BDTRInitStructure;

uint32_t Common_TIM1_RCC_Initialize(uint32_t hclk_division)
{
    uint32_t TIM1_clock;

    RCC_ClocksType RCC_Clocks;

    RCC_AHB_Peripheral_Clock_Enable(RCC_AHB_PERIPH_GPIOA | RCC_AHB_PERIPH_GPIOB |
                                    RCC_AHB_PERIPH_GPIOC | RCC_AHB_PERIPH_GPIOD);

    RCC_APB2_Peripheral_Clock_Enable(RCC_APB2_PERIPH_AFIO);

    RCC_Pclk2_Config(hclk_division);
    RCC_APB2_Peripheral_Clock_Enable(RCC_APB2_PERIPH_TIM1);

    RCC_Clocks_Frequencies_Value_Get(&RCC_Clocks);


    if(RCC_Clocks.HclkFreq > RCC_Clocks.Pclk2Freq)
    {
        TIM1_clock = RCC_Clocks.Pclk2Freq * 2;
    }
    else
    {
        TIM1_clock = RCC_Clocks.Pclk2Freq;
    }
    return TIM1_clock;
}



void Common_TIM_Base_Initialize(uint16_t period, uint16_t prescaler)
{
    TIM_Base_Struct_Initialize(&TIM_TimeBaseStructure);
    TIM_TimeBaseStructure.Period    = period;
    TIM_TimeBaseStructure.Prescaler = prescaler;
    TIM_TimeBaseStructure.ClkDiv    = 0;
    TIM_TimeBaseStructure.RepetCnt  = 1;     /* 每2个半周期(1个完整PWM周期)产生更新事件 */
    TIM_TimeBaseStructure.CntMode   = TIM_CNT_MODE_CENTER_ALIGN1;

    TIM_Base_Initialize(TIM1, &TIM_TimeBaseStructure);
}
void Init_Gpio_TIM1_PWM(void)
{

    TIM1ClockFrequency = Common_TIM1_RCC_Initialize(RCC_HCLK_DIV2);

    GPIO_InitType GPIO_InitStructure;

    GPIO_Structure_Initialize(&GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Mode  = GPIO_MODE_AF_PP;
    GPIO_InitStructure.GPIO_Current = GPIO_DS_12MA;

    /* TIM1 CHx pins init */
    GPIO_InitStructure.Pin        = TIM1_REMAP0_CH1_PIN;
    GPIO_InitStructure.GPIO_Alternate = TIM1_REMAP0_CH1_AF;
    GPIO_Peripheral_Initialize(TIM1_REMAP0_CH1_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.Pin        = TIM1_REMAP0_CH2_PIN;
    GPIO_InitStructure.GPIO_Alternate = TIM1_REMAP0_CH2_AF;
    GPIO_Peripheral_Initialize(TIM1_REMAP0_CH2_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.Pin        = TIM1_REMAP0_CH3_PIN;
    GPIO_InitStructure.GPIO_Alternate = TIM1_REMAP0_CH3_AF;
    GPIO_Peripheral_Initialize(TIM1_REMAP0_CH3_PORT, &GPIO_InitStructure);

    /* TIM1 CHxN pins ini. CH4N is only for TIM1 */
    GPIO_InitStructure.Pin        = TIM1_REMAP0_CH1N_PIN;
    GPIO_InitStructure.GPIO_Alternate = TIM1_REMAP0_CH1N_AF;
    GPIO_Peripheral_Initialize(TIM1_REMAP0_CH1N_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.Pin        = TIM1_REMAP0_CH2N_PIN;
    GPIO_InitStructure.GPIO_Alternate = TIM1_REMAP0_CH2N_AF;
    GPIO_Peripheral_Initialize(TIM1_REMAP0_CH2N_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.Pin        = TIM1_REMAP0_CH3N_PIN;
    GPIO_InitStructure.GPIO_Alternate = TIM1_REMAP0_CH3N_AF;
    GPIO_Peripheral_Initialize(TIM1_REMAP0_CH3N_PORT, &GPIO_InitStructure);

    /* PB12 — TIM1_BKIN 刹车输入，上拉 */
    GPIO_InitStructure.Pin            = TIM1_BREAK_PIN;
    GPIO_InitStructure.GPIO_Mode      = GPIO_MODE_INPUT;
    GPIO_InitStructure.GPIO_Pull      = GPIO_PULL_UP;
    GPIO_InitStructure.GPIO_Alternate = TIM1_BREAK_AF;
    GPIO_Peripheral_Initialize(TIM1_BREAK_PORT, &GPIO_InitStructure);
}




void Tim1_PWM_Init(void)
{
    TimerPeriod = PWM_PERIOD;  /* 3199，中心对齐20kHz */
    /* 初始占空比全部 50%，三相平衡，与 STM32 原版一致 */
    Channel1Pulse = TimerPeriod / 2;
    Channel2Pulse = TimerPeriod / 2;
    Channel3Pulse = TimerPeriod / 2;

    Common_TIM_Base_Initialize(TimerPeriod,0);

    TIM_Output_Channel_Struct_Initialize(&TIM_OCInitStructure);

    /* Channel 1, 2 and 3 Configuration in PWM mode */
    TIM_OCInitStructure.OcMode       = TIM_OCMODE_PWM1;
    TIM_OCInitStructure.OutputState  = TIM_OUTPUT_STATE_ENABLE;
    TIM_OCInitStructure.OutputNState = TIM_OUTPUT_NSTATE_ENABLE;
    TIM_OCInitStructure.Pulse        = Channel1Pulse;
    TIM_OCInitStructure.OcPolarity   = TIM_OC_POLARITY_HIGH;
    TIM_OCInitStructure.OcNPolarity  = TIM_OCN_POLARITY_HIGH;
    TIM_OCInitStructure.OcIdleState  = TIM_OC_IDLE_STATE_RESET;
    TIM_OCInitStructure.OcNIdleState = TIM_OCN_IDLE_STATE_RESET;
    TIM_Output_Channel1_Initialize(TIM1, &TIM_OCInitStructure);

    TIM_OCInitStructure.Pulse = Channel2Pulse;
    TIM_Output_Channel2_Initialize(TIM1, &TIM_OCInitStructure);

    TIM_OCInitStructure.Pulse = Channel3Pulse;
    TIM_Output_Channel3_Initialize(TIM1, &TIM_OCInitStructure);

    /* Output Compare Active Mode configuration: Channel4 */
    /* The CH4N if only for TIM1, not for TIM1 */
    TIM_OCInitStructure.Pulse = channel4Pulse;
    TIM_Output_Channel4_Initialize(TIM1, &TIM_OCInitStructure);

    TIM_Output_Channel1_Preload_Set(TIM1, TIM_OC_PRELOAD_ENABLE);
    TIM_Output_Channel2_Preload_Set(TIM1, TIM_OC_PRELOAD_ENABLE);
    TIM_Output_Channel3_Preload_Set(TIM1, TIM_OC_PRELOAD_ENABLE);
    TIM_Auto_Reload_Preload_Enable(TIM1);

    /* Automatic Output enable, Break, dead time and lock configuration*/
    TIM_Break_And_Dead_Time_Struct_Initialize(&TIM_BDTRInitStructure);

    TIM_BDTRInitStructure.OssrState       = TIM_OSSR_STATE_ENABLE;
    TIM_BDTRInitStructure.OssiState       = TIM_OSSI_STATE_ENABLE;
    TIM_BDTRInitStructure.LockLevel       = TIM_LOCK_LEVEL_1;
    TIM_BDTRInitStructure.DeadTime        = 100;  /* ~780ns @ 128MHz */
    TIM_BDTRInitStructure.Break           = TIM_BREAK_IN_DISABLE;   /* VFO_ENABLE=0，无需刹车 */
    TIM_BDTRInitStructure.BreakPolarity   = TIM_BREAK_POLARITY_HIGH;
    TIM_BDTRInitStructure.AutomaticOutput = TIM_AUTO_OUTPUT_ENABLE;
    TIM_BDTRInitStructure.IomBreakEn      = false;

    TIM_Break_And_Dead_Time_Set(TIM1, &TIM_BDTRInitStructure);

    /* ── 中断使能 ── */
    TIM_Interrupt_Enable(TIM1, TIM_INT_UPDATE | TIM_INT_BREAK);

    /* ── NVIC：TIM1_BRK最高优先级，TIM1_UP次之 ── */
    NVIC_InitType NVIC_InitStructure;
    NVIC_Priority_Group_Set(NVIC_PER2_SUB2_PRIORITYGROUP);

    NVIC_InitStructure.NVIC_IRQChannel                   = TIM1_BRK_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0u;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0u;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Initializes(&NVIC_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel                   = TIM1_UP_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1u;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0u;
    NVIC_Initializes(&NVIC_InitStructure);

    /* 清除挂起标志 */
    TIM_Flag_Clear(TIM1, TIM_FLAG_BREAK | TIM_FLAG_UPDATE);
    TIM_Interrupt_Status_Clear(TIM1, TIM_INT_BREAK | TIM_INT_UPDATE);

    /* 初始关闭，等 VF_MotorStart_StartFreqQ8() 统一开启 */
    TIM_Off(TIM1);
    TIM_PWM_Output_Disable(TIM1);
}
