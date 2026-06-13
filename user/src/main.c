#include "main.h"

volatile uint32_t g_systick_500us = 0u;

/* ═══════════════════════════════════════════════════════════════
 * 简易 SPWM 测试模式 — 固定频率 + 固定幅度，三相互补正弦输出
 * 256 点全周期正弦表 (0-255，中心 128)
 * 相位用 ISR 计数直接分频
 * ═══════════════════════════════════════════════════════════════ */
#define SPWM_SIN_RES  256u

/* ── 可调参数 ── */
static          uint16_t g_spwm_depth  = 600u;        /* 调制深度 ticks, 600→~25%调制 @160V */
static          uint8_t  g_spwm_freq   = 50u;         /* 输出频率 Hz */

/* 相位步进 Q16: step = 256 * freq * 65536 / PWM_FREQ */
#define SPWM_STEP_Q16(f)  ((uint32_t)((16777216ul * (uint32_t)(f)) / (uint32_t)PWM_FREQ))

volatile uint8_t         g_spwm_run    = 0u;
static volatile uint32_t g_spwm_phase  = 0u;

static const uint8_t spwm_sin[256] = {
    128,131,134,137,140,144,147,150,153,156,159,162,165,168,171,174,
    177,179,182,185,188,191,193,196,199,201,204,206,208,211,213,215,
    218,220,222,224,226,228,230,232,234,235,237,239,240,242,243,244,
    246,247,248,249,250,251,252,253,253,254,254,255,255,255,255,255,
    255,255,255,255,255,255,254,254,253,253,252,251,250,249,248,247,
    246,244,243,242,240,239,237,235,234,232,230,228,226,224,222,220,
    218,215,213,211,208,206,204,201,199,196,193,191,188,185,182,179,
    177,174,171,168,165,162,159,156,153,150,147,144,140,137,134,131,
    128,125,122,119,116,112,109,106,103,100, 97, 94, 91, 88, 85, 82,
     79, 77, 74, 71, 68, 65, 63, 60, 57, 55, 52, 50, 48, 45, 43, 41,
     38, 36, 34, 32, 30, 28, 26, 24, 22, 21, 19, 17, 16, 14, 13, 12,
     10,  9,  8,  7,  6,  5,  4,  3,  3,  2,  2,  1,  1,  1,  1,  1,
      1,  1,  1,  1,  1,  1,  2,  2,  3,  3,  4,  5,  6,  7,  8,  9,
     10, 12, 13, 14, 16, 17, 19, 21, 22, 24, 26, 28, 30, 32, 34, 36,
     38, 41, 43, 45, 48, 50, 52, 55, 57, 60, 63, 65, 68, 71, 74, 77,
     79, 82, 85, 88, 91, 94, 97,100,103,106,109,112,116,119,122,125
};

static void spwm_update(void)
{
    int32_t  center = (int32_t)(PWM_PERIOD / 2u);
    uint32_t phase  = g_spwm_phase;
    uint32_t step   = SPWM_STEP_Q16(g_spwm_freq);
    int32_t  u, v, w;
    uint16_t ccr1, ccr2, ccr3;

    /* 三相 120° 相位: U=0°, V=+120°, W=+240° */
    u = (int32_t)spwm_sin[(uint8_t)( phase                         >> 16)] - 128;
    v = (int32_t)spwm_sin[(uint8_t)((phase + 0x55555555ul)        >> 16)] - 128;
    w = (int32_t)spwm_sin[(uint8_t)((phase + 0xAAAAAAABul)        >> 16)] - 128;

    ccr1 = (uint16_t)(center + u * (int32_t)g_spwm_depth / 128);
    ccr2 = (uint16_t)(center + v * (int32_t)g_spwm_depth / 128);
    ccr3 = (uint16_t)(center + w * (int32_t)g_spwm_depth / 128);

    if (ccr1 < 200u) ccr1 = 200u; if (ccr1 > (uint16_t)(PWM_PERIOD - 200u)) ccr1 = (uint16_t)(PWM_PERIOD - 200u);
    if (ccr2 < 200u) ccr2 = 200u; if (ccr2 > (uint16_t)(PWM_PERIOD - 200u)) ccr2 = (uint16_t)(PWM_PERIOD - 200u);
    if (ccr3 < 200u) ccr3 = 200u; if (ccr3 > (uint16_t)(PWM_PERIOD - 200u)) ccr3 = (uint16_t)(PWM_PERIOD - 200u);

    TIM_Compare1_Set(TIM1, ccr1);
    TIM_Compare2_Set(TIM1, ccr2);
    TIM_Compare3_Set(TIM1, ccr3);

    g_spwm_phase = phase + step;
}


/* ── 串口命令处理：byte[8]==0x3C 停止，否则启动 ── */
static void Uart_Command_Process(uint8_t *buf)
{
    if (buf[8] == 0x3Cu)           /* 停止 + 清除故障 */
    {
        if (g_spwm_run != 0u)
        {
            TIM_PWM_Output_Disable(TIM1);
            TIM_Off(TIM1);
            FAN_OFF();
            g_spwm_run = 0u;
            g_spwm_phase = 0u;
        }
        Fault_ClearByStopCommand();
    }
    else if (SimpleFault_Code == SIMPLE_FAULT_NONE)  /* 无故障才允许启动 */
    {
        if (g_spwm_run == 0u)
        {
            g_spwm_phase = 0u;
            MAIN_RELAY_ON();
            FAN_ON();
            TIM_Flag_Clear(TIM1, TIM_FLAG_BREAK | TIM_FLAG_UPDATE);
            TIM_Interrupt_Status_Clear(TIM1, TIM_INT_BREAK | TIM_INT_UPDATE);
            TIM_On(TIM1);
            TIM_PWM_Output_Enable(TIM1);
            g_spwm_run = 1u;
        }
    }
}

int main(void)
{
    RCC_ClocksType clk;

    GPIO_LED_Init();
    Init_HOST_JDQ();

    /* PB12 VFO 检测，普通 GPIO 输入上拉 */
    VFO_GPIO_Init();

    /* ADC + DMA — 故障检测采样 */
    ADC_GPIO_Init();
    ADC_init();
    ADC_CurrentSample_InitOffset();

    Init_Gpio_TIM1_PWM();
    Tim1_PWM_Init();

    /* USART2 + USART3 初始化 */
    USART2_GPIO_Init();
    USART2_Init();
    USART3_GPIO_Init();
    USART3_Init();

    /* SysTick 500µs 中断 */
    RCC_Clocks_Frequencies_Value_Get(&clk);
    SysTick->LOAD = (clk.SysclkFreq / 2000u) - 1u;
    SysTick->VAL  = 0u;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_TICKINT_Msk | SysTick_CTRL_ENABLE_Msk;

    /* ── 升降电机测试状态机：升2s → 降2s → 停2s，循环 ── */
    #define LIFT_PHASE_TICKS  4000u   /* 2s = 4000 × 500µs */
    enum { LIFT_UP = 0, LIFT_DOWN, LIFT_STOP };
    {
        static uint8_t  lift_state = LIFT_UP;
        static uint32_t lift_tick  = 0u;
        uint32_t now = g_systick_500us;

        if ((int32_t)(now - lift_tick) >= 0)
        {
            switch (lift_state)
            {
                case LIFT_UP:
                    UP_RELAY_ON();
                    DOWN_RELAY_OFF();
                    lift_state = LIFT_DOWN;
                    break;
                case LIFT_DOWN:
                    UP_RELAY_OFF();
                    DOWN_RELAY_ON();
                    lift_state = LIFT_STOP;
                    break;
                default:
                    UP_RELAY_OFF();
                    DOWN_RELAY_OFF();
                    lift_state = LIFT_UP;
                    break;
            }
            lift_tick = now + LIFT_PHASE_TICKS;
        }
    }

    while (1)
    {
        /* 采样 + 故障检测 */
        ADC_CurrentSample_Update();
        Fault_Process(g_systick_500us);
        if (SimpleFault_Code != SIMPLE_FAULT_NONE && g_spwm_run != 0u)
        {
            /* 故障发生 → 立即停 SPWM */
            TIM_PWM_Output_Disable(TIM1);
            TIM_Off(TIM1);
            FAN_OFF();
            g_spwm_run = 0u;
            g_spwm_phase = 0u;
        }

        /* USART2 命令 */
        if (Usart2_RxComplete == 1u)
        {
            Uart_Command_Process(Usart2_RxBuffer);
            Usart2_RxComplete = 0u;
            Usart2_RxCounter = 0u;
            USART_Interrput_Enable(USART2_PERIPH, USART_INT_RXDNE);
        }

        /* USART3 命令 */
        if (Usart3_RxComplete == 1u)
        {
            Uart_Command_Process(Usart3_RxBuffer);
            Usart3_RxComplete = 0u;
            Usart3_RxCounter = 0u;
            USART_Interrput_Enable(UART3, USART_INT_RXDNE);
        }
    }
}

void SysTick_Handler(void)
{
    g_systick_500us++;
}

void TIM1_UP_IRQHandler(void)
{
    if (TIM_Interrupt_Status_Get(TIM1, TIM_INT_UPDATE) != RESET)
    {
        TIM_Interrupt_Status_Clear(TIM1, TIM_INT_UPDATE);
        if (g_spwm_run != 0u)
            spwm_update();
    }
}

void TIM1_BRK_IRQHandler(void)
{
    if (TIM_Interrupt_Status_Get(TIM1, TIM_INT_BREAK) != RESET)
    {
        TIM_Interrupt_Status_Clear(TIM1, TIM_INT_BREAK);
    }
}
