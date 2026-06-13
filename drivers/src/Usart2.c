#include "main.h"

/* ===== 接收缓冲区 ===== */
volatile uint8_t  Usart2_RxComplete = 0u;
uint8_t           Usart2_RxBuffer[USART2_PKT_LEN] = {0u};
volatile uint8_t  Usart2_RxCounter = 0u;

/**
 * @brief  USART2 GPIO 初始化 — PA2(TX) PA3(RX), AF5
 * @note   参考官方示例 GPIO_Configuration() 中 USARTz 段的写法
 */
void USART2_GPIO_Init(void)
{
    RCC_AHB_Peripheral_Clock_Enable(RCC_AHB_PERIPH_GPIOA);
    RCC_APB1_Peripheral_Clock_Enable(RCC_APB1_PERIPH_USART2);

    GPIO_InitType GPIO_InitStructure;
    GPIO_Structure_Initialize(&GPIO_InitStructure);

    /* PA2 — USART2 TX */
    GPIO_InitStructure.Pin            = USART2_TX_PIN;
    GPIO_InitStructure.GPIO_Mode      = GPIO_MODE_AF_PP;
    GPIO_InitStructure.GPIO_Alternate = USART2_TX_AF;
    GPIO_InitStructure.GPIO_Pull      = GPIO_PULL_UP;
    GPIO_Peripheral_Initialize(USART2_GPIO, &GPIO_InitStructure);

    /* PA3 — USART2 RX */
    GPIO_InitStructure.Pin            = USART2_RX_PIN;
    GPIO_InitStructure.GPIO_Alternate = USART2_RX_AF;
    GPIO_Peripheral_Initialize(USART2_GPIO, &GPIO_InitStructure);
}

/**
 * @brief  USART2 初始化 — 9600-8-N-1, 仅使能 RXNE 中断
 * @note   参考官方示例 NVIC_Configuration() + USART 配置段写法
 */
void USART2_Init(void)
{
    NVIC_InitType NVIC_InitStructure;

    NVIC_Priority_Group_Set(NVIC_PER2_SUB2_PRIORITYGROUP);
    NVIC_InitStructure.NVIC_IRQChannel          = USART2_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd       = ENABLE;
    NVIC_Initializes(&NVIC_InitStructure);

    USART_InitType USART_InitStructure;
    USART_Structure_Initializes(&USART_InitStructure);
    USART_InitStructure.BaudRate            = USART2_BAUDRATE;
    USART_InitStructure.WordLength          = USART_WL_8B;
    USART_InitStructure.StopBits            = USART_STPB_1;
    USART_InitStructure.Parity              = USART_PE_NO;
    USART_InitStructure.HardwareFlowControl = USART_HFCTRL_NONE;
    USART_InitStructure.Mode                = USART_MODE_RX | USART_MODE_TX;
    USART_Initializes(USART2_PERIPH, &USART_InitStructure);

    /* 仅使能 RXNE 中断，TX 使用轮询 */
    USART_Interrput_Enable(USART2_PERIPH, USART_INT_RXDNE);
    USART_Enable(USART2_PERIPH);
}

/**
 * @brief  USART2 发送 — 轮询方式（不使用 TX 中断）
 */
void USART2_SendBuf(uint8_t* buf, uint16_t len)
{
    for (uint16_t i = 0u; i < len; i++)
    {
        while (USART_Flag_Status_Get(USART2_PERIPH, USART_FLAG_TXDE) == RESET);
        USART2_PERIPH->DAT = buf[i];
    }
    while (USART_Flag_Status_Get(USART2_PERIPH, USART_FLAG_TXC) == RESET);
}

/**
 * @brief  USART2 中断服务函数
 * @note   参考官方示例 USARTy_IRQHandler / USARTz_IRQHandler 写法
 *         RXNE 逐字节接收 + 帧头 0x57 同步 + 错误处理
 */
void USART2_IRQHandler(void)
{
    /* ---- RXNE: 接收到一个字节 ---- */
    if (USART_Interrupt_Status_Get(USART2_PERIPH, USART_INT_RXDNE) != RESET)
    {
        uint8_t byte = (uint8_t)USART_Data_Receive(USART2_PERIPH);

        if (Usart2_RxCounter == 0u)
        {
            /* 等待帧头 0x57，其余字节丢弃，保证帧同步 */
            if (byte == USART2_FRAME_HEAD)
            {
                Usart2_RxBuffer[0] = byte;
                Usart2_RxCounter = 1u;
            }
        }
        else
        {
            Usart2_RxBuffer[Usart2_RxCounter++] = byte;
            if (Usart2_RxCounter >= USART2_PKT_LEN)
            {
                USART_Interrput_Disable(USART2_PERIPH, USART_INT_RXDNE);
                Usart2_RxComplete = 1u;
            }
        }
    }

    /* ---- 错误处理：清除所有错误标志（参考官方示例） ---- */
    if ((USART_Flag_Status_Get(USART2_PERIPH, USART_FLAG_OREF) != RESET) ||
        (USART_Flag_Status_Get(USART2_PERIPH, USART_FLAG_NEF)  != RESET) ||
        (USART_Flag_Status_Get(USART2_PERIPH, USART_FLAG_PEF)  != RESET) ||
        (USART_Flag_Status_Get(USART2_PERIPH, USART_FLAG_FEF)  != RESET))
    {
        /* 先读 STS 再读 DAT 以清除所有错误标志 */
        (void)USART2_PERIPH->STS;
        (void)USART2_PERIPH->DAT;
        /* 错误后重置接收计数器，重新同步帧 */
        Usart2_RxCounter = 0u;
    }
}
