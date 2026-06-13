#include "main.h"


void Delay(u32 nCount)
{
    volatile u32 i;

    for (i = 0u; i < nCount; i++)
    {
        __NOP();
    }
}

void GPIO_LED_Init(void)
{
    GPIO_InitType GPIO_InitStructure;

    RCC_AHB_Peripheral_Clock_Enable(RCC_AHB_PERIPH_GPIOC);

    GPIO_Structure_Initialize(&GPIO_InitStructure);

    GPIO_InitStructure.Pin = GPIO_PIN_15;
    GPIO_InitStructure.GPIO_Mode  = GPIO_MODE_OUT_PP;
    GPIO_InitStructure.GPIO_Current = GPIO_DS_4MA;
    GPIO_Peripheral_Initialize(GPIOC, &GPIO_InitStructure);
    GPIO_Pins_Reset(GPIOC,GPIO_PIN_15);
}

/*
    初始化主继电器,升降电机,风扇等控制IO
    主继电器PA1
    电机升PA15
    电机降PB9
    蜂鸣器PB5
    风扇PA0
*/
void Init_HOST_JDQ(void)
{
    GPIO_InitType GPIO_InitStructure;
    RCC_AHB_Peripheral_Clock_Enable(RCC_AHB_PERIPH_GPIOA | RCC_AHB_PERIPH_GPIOB);
    GPIO_Structure_Initialize(&GPIO_InitStructure);
    GPIO_InitStructure.Pin = GPIO_PIN_5 | GPIO_PIN_9;   
    GPIO_InitStructure.GPIO_Mode  = GPIO_MODE_OUT_PP;
    GPIO_InitStructure.GPIO_Current = GPIO_DS_4MA;
    GPIO_Peripheral_Initialize(GPIOB, &GPIO_InitStructure);

    GPIO_InitStructure.Pin = GPIO_PIN_0 | GPIO_PIN_1;   
    GPIO_InitStructure.GPIO_Mode  = GPIO_MODE_OUT_PP;
    GPIO_InitStructure.GPIO_Current = GPIO_DS_4MA;
    GPIO_Peripheral_Initialize(GPIOA, &GPIO_InitStructure);

        /* Configure  PA15 (JTDI) as gpio */
    GPIO_InitStructure.Pin            = JTDI_PIN;
    GPIO_InitStructure.GPIO_Mode      = GPIO_MODE_OUT_PP;
    /* Initialize GPIO */
    GPIO_Peripheral_Initialize(JTDI_PORT, &GPIO_InitStructure);

    /* 整体版主继电器默认打开：PA1/CN4-8 吸合 */
    GPIO_Pins_Set(MAIN_RELAY_PORT,MAIN_RELAY_PIN);
    /* 整体版风扇关闭：PA0，高电平有效 */
    GPIO_Pins_Reset(FAN_PORT,FAN_PIN);
    /* 蜂鸣器关闭：PB5/BEEP，默认低电平关闭 */
    GPIO_Pins_Reset(BUZZER_PORT,BUZZER_PIN);
    /* 升降继电器关闭 */
    GPIO_Pins_Reset(UP_RELAY_PORT,UP_RELAY_PIN);
    GPIO_Pins_Reset(DOWN_RELAY_PORT,DOWN_RELAY_PIN);
}

void ADC_GPIO_Init(void)
{
    //使能DMA,ADC
    RCC_AHB_Peripheral_Clock_Enable(RCC_AHB_PERIPH_DMA | RCC_AHB_PERIPH_GPIOA |RCC_AHB_PERIPH_GPIOB |RCC_AHB_PERIPH_ADC);
    ADC_Clock_Mode_Config(ADC_CKMOD_AHB, RCC_ADCHCLK_DIV16);
    RCC_ADC_1M_Clock_Config(RCC_ADC1MCLK_SRC_HSE, RCC_ADC1MCLK_DIV8);  //selsect HSE as RCC ADC1M CLK Source




    GPIO_InitType GPIO_InitStructure;
    GPIO_Structure_Initialize(&GPIO_InitStructure);
    /* Configure adc input as analog input -------------------------*/

    GPIO_InitStructure.Pin = GPIO_PIN_5| GPIO_PIN_7 | GPIO_PIN_6;   //温度 HV采样,IB_OUT
    GPIO_InitStructure.GPIO_Mode = GPIO_MODE_ANALOG;
    GPIO_Peripheral_Initialize(GPIOA, &GPIO_InitStructure);

    GPIO_InitStructure.Pin = GPIO_PIN_1 ;   //IA_OUT
    GPIO_InitStructure.GPIO_Mode = GPIO_MODE_ANALOG;
    GPIO_Peripheral_Initialize(GPIOB, &GPIO_InitStructure);
    //
}


void VFO_GPIO_Init(void)
{
    GPIO_InitType GPIO_InitStructure;
    RCC_AHB_Peripheral_Clock_Enable(RCC_AHB_PERIPH_GPIOB);
    GPIO_Structure_Initialize(&GPIO_InitStructure);
    GPIO_InitStructure.Pin       = GPIO_PIN_12;   /* PB12 — VFO检测，上拉 */
    GPIO_InitStructure.GPIO_Mode = GPIO_MODE_INPUT;
    GPIO_InitStructure.GPIO_Pull = GPIO_PULL_UP;
    GPIO_Peripheral_Initialize(GPIOB, &GPIO_InitStructure);
}

void USART3_GPIO_Init(void)
{

    RCC_AHB_Peripheral_Clock_Enable(RCC_AHB_PERIPH_GPIOB);

    RCC_APB2_Peripheral_Clock_Enable(RCC_APB2_PERIPH_UART3);

    GPIO_InitType GPIO_InitStructure;
    /* Initialize GPIO_InitStructure */
    GPIO_Structure_Initialize(&GPIO_InitStructure);

    GPIO_InitStructure.Pin            = GPIO_PIN_10;    
    GPIO_InitStructure.GPIO_Mode      = GPIO_MODE_AF_PP;
    GPIO_InitStructure.GPIO_Alternate = GPIO_AF10_UART3;
    GPIO_InitStructure.GPIO_Pull      = GPIO_PULL_UP;
    GPIO_Peripheral_Initialize(GPIOB, &GPIO_InitStructure);

    /* Configure USARTx Rx as alternate function push-pull and pull-up */
    GPIO_InitStructure.Pin            = GPIO_PIN_11;
    GPIO_InitStructure.GPIO_Alternate = GPIO_AF10_UART3;
    GPIO_Peripheral_Initialize(GPIOB, &GPIO_InitStructure);   
}



