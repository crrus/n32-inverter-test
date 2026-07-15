#include "main.h"

volatile uint32_t g_systick_500us = 0u;

/* SPWM 运行标志：由串口命令置位，供故障逻辑读取
 * （实际三相波形由 V/F 开环模块 vf_motor_start.c 生成） */
volatile uint8_t g_spwm_run       = 0u;
static   uint32_t last_toggle_tick = 0u;


typedef enum
{
    UP1,
    DOWN1,
    NULL1,
    NULL2,
}motor_state;
uint8_t state = NULL1;
static void test_up_dowm(void)
{
    switch (state)
    {
    case NULL1:
        UP_RELAY_OFF();
        DOWN_RELAY_OFF();
        state = UP1;
        break;
    case UP1:
        UP_RELAY_ON();

        DOWN_RELAY_OFF();
        state = NULL2;
        break;
    case NULL2:
        UP_RELAY_OFF();
        DOWN_RELAY_OFF();
        state = DOWN1;
        break;
    case DOWN1:
        UP_RELAY_OFF();
        DOWN_RELAY_ON();
        state = NULL1;
        break;
    default:
        break;
    }
}

/* ── 串口命令处理：byte[8]==0x3C 停止，否则启动 ── */
static void Uart_Command_Process(uint8_t *buf)
{
    if (buf[8] == 0x3Cu)           /* 停止 + 清除故障 */
    {
        g_spwm_run = 0u;
        VF_MotorStart_Stop();          /* 先硬停 TIM1/PWM，再清状态，避免 CCR 冻结直流注入 */
        Fault_ClearByStopCommand();    /* 清故障（即使空载锁死也能清）*/
    }
    else if (SimpleFault_Code == SIMPLE_FAULT_NONE)  /* 无故障才允许启动 */
    {
        if (g_spwm_run == 0u)
        {
            g_spwm_run = 1u;
            /* V/F 开环启动：从 VF_START_FREQ_Q8(5Hz) 起按斜坡升到目标频率(15Hz)，
             * 带幅值软启动 + 低频转矩提升 + 母线补偿，避免开环直接满速导致抖动。
             * MAIN_RELAY / FAN / TIM 使能都在该函数内完成。 */
            VF_MotorStart_StartFreqQ8((uint16_t)VF_CMD_RUN_FREQ_Q8);
        }
    }
}

/* ═══════════════════════════════════════════════════════════════
 * 调试串口打印（不依赖 printf，整数手工格式化）
 * 一行输出全部关键量，便于定位上电报警是哪一项
 * ═══════════════════════════════════════════════════════════════ */
static int dbg_puts(char *b, int p, const char *s)
{
    while (*s != '\0') b[p++] = *s++;
    return p;
}

static int dbg_puti(char *b, int p, int32_t v)
{
    char     tmp[12];
    int      n = 0;
    uint32_t u;

    if (v < 0) { b[p++] = '-'; u = (uint32_t)(-v); }
    else       { u = (uint32_t)v; }

    do { tmp[n++] = (char)('0' + (u % 10u)); u /= 10u; } while (u != 0u);
    while (n > 0) b[p++] = tmp[--n];
    return p;
}

/* 一位小数：传入已 ×10 的整数值 */
static int dbg_putf1(char *b, int p, int32_t x10)
{
    int32_t ip = x10 / 10;
    int32_t fp = (x10 >= 0) ? (x10 % 10) : ((-x10) % 10);

    if (x10 < 0 && ip == 0) b[p++] = '-';   /* -0.x 时补负号 */
    p = dbg_puti(b, p, ip);
    b[p++] = '.';
    b[p++] = (char)('0' + (char)fp);
    return p;
}

static const char *Fault_Name(uint8_t code)
{
    switch (code)
    {
        case SIMPLE_FAULT_OVER_CURRENT:  return "OVC";   /* 过流 3声 */
        case SIMPLE_FAULT_OVER_VOLTAGE:  return "OVV";   /* 过压 2声 */
        case SIMPLE_FAULT_HARDWARE_VFO:  return "VFO";   /* 刹车 1声 */
        case SIMPLE_FAULT_UNDER_VOLTAGE: return "UVV";   /* 欠压 4声 */
        case SIMPLE_FAULT_OVER_TEMP:     return "OVT";   /* 过温 5声 */
        default:                         return "OK";
    }
}

static void Debug_PrintStatus(void)
{
    char    buf[128];
    int     p = 0;
    float   t = ADCSampPara.IPM_Temperature_C;
    int32_t t_x10 = (int32_t)(t * 10.0f + (t >= 0.0f ? 0.5f : -0.5f));

    p = dbg_puts(buf, p, "F=");
    p = dbg_puti(buf, p, SimpleFault_Code);
    buf[p++] = '(';
    p = dbg_puts(buf, p, Fault_Name(SimpleFault_Code));
    buf[p++] = ')';

    p = dbg_puts(buf, p, " Vbus=");
    p = dbg_puti(buf, p, ADCSampPara.BusVoltage_V);
    p = dbg_puts(buf, p, "V Vadc=");
    p = dbg_puti(buf, p, ADCSampPara.BusVoltage_ADC);

    p = dbg_puts(buf, p, " Imax=");
    p = dbg_puti(buf, p, ADCSampPara.MotorCurrent_mA);
    p = dbg_puts(buf, p, " Iu=");
    p = dbg_puti(buf, p, ADCSampPara.CurU_mA);
    p = dbg_puts(buf, p, " Iw=");
    p = dbg_puti(buf, p, ADCSampPara.CurW_mA);

    p = dbg_puts(buf, p, " oU=");
    p = dbg_puti(buf, p, ADCSampPara.OffsetPhaseU_Curr);
    p = dbg_puts(buf, p, " oW=");
    p = dbg_puti(buf, p, ADCSampPara.OffsetPhaseW_Curr);
    p = dbg_puts(buf, p, " aU=");
    p = dbg_puti(buf, p, ADCSampPara.CurU_ADC);
    p = dbg_puts(buf, p, " aW=");
    p = dbg_puti(buf, p, ADCSampPara.CurW_ADC);

    p = dbg_puts(buf, p, " T=");
    p = dbg_putf1(buf, p, t_x10);
    buf[p++] = 'C';

    p = dbg_puts(buf, p, " Fhz=");
    p = dbg_puti(buf, p, (int32_t)(VF_MotorStart_GetFreqQ8() >> 8));   /* 当前输出频率(整数Hz) */

    p = dbg_puts(buf, p, " VFO=");
    p = dbg_puti(buf, p, GPIO_Input_Pin_Data_Get(GPIOB, GPIO_PIN_12));
    p = dbg_puts(buf, p, " RUN=");
    p = dbg_puti(buf, p, g_spwm_run);

    buf[p++] = '\r';
    buf[p++] = '\n';

    USART2_SendBuf((uint8_t *)buf, (uint16_t)p);
    USART3_SendBuf((uint8_t *)buf, (uint16_t)p);
}

int main(void)
{
    RCC_ClocksType clk;

    GPIO_LED_Init();
    Init_HOST_JDQ();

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

    while (1)
    {

        /* 采样 + 故障检测 */
        ADC_CurrentSample_Update();
        VF_MotorStart_Task500us(g_systick_500us);   /* 母线电压滑动平均，供 V/F 补偿 */
        Fault_Process(g_systick_500us);

        /* 每秒通过 USART2+USART3 发送完整调试信息 */
        {
            static uint32_t temp_tick = 0u;
            if (g_systick_500us - temp_tick >= 2000u)
            {
                temp_tick = g_systick_500us;
                Debug_PrintStatus();
            }
        }

        if (g_systick_500us - last_toggle_tick >= 10000)
        {
            last_toggle_tick = g_systick_500us;
            if(g_spwm_run == 1)
            {
               test_up_dowm();
            }
        }

        if (SimpleFault_Code != SIMPLE_FAULT_NONE && g_spwm_run != 0u)
        {
            /* 故障发生 → 立即停机（Fault_Process 已停 PWM，这里同步用户运行标志）*/
            VF_MotorStart_Stop();
            g_spwm_run = 0u;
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
        VF_MotorStart_OnPwmUpdateISR();   /* V/F 开环：相位/斜坡/软启动均在此推进 */
    }
}

void TIM1_BRK_IRQHandler(void)
{
    if (TIM_Interrupt_Status_Get(TIM1, TIM_INT_BREAK) != RESET)
    {
        TIM_Interrupt_Status_Clear(TIM1, TIM_INT_BREAK);
    }
}
