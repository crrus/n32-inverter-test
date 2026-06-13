#include "main.h"

/* ===== RX: 中断逐字节接收 ===== */
volatile uint8_t  Usart3_RxComplete = 0u;
uint8_t           Usart3_RxBuffer[USART3_PKT_LEN] = {0u};
volatile uint8_t  Usart3_RxCounter = 0u;

static void NVIC_Configuration(void)
{
    NVIC_InitType NVIC_InitStructure;

    NVIC_Priority_Group_Set(NVIC_PER2_SUB2_PRIORITYGROUP);
    NVIC_InitStructure.NVIC_IRQChannel           = UART3_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd        = ENABLE;
    NVIC_Initializes(&NVIC_InitStructure);
}

void USART3_Init(void)
{
    NVIC_Configuration();

    USART_InitType USART_InitStructure;
    USART_Structure_Initializes(&USART_InitStructure);
    USART_InitStructure.BaudRate            = 1200;
    USART_InitStructure.WordLength          = USART_WL_8B;
    USART_InitStructure.StopBits            = USART_STPB_1;
    USART_InitStructure.Parity              = USART_PE_NO;
    USART_InitStructure.HardwareFlowControl = USART_HFCTRL_NONE;
    USART_InitStructure.Mode                = USART_MODE_RX | USART_MODE_TX;
    USART_Initializes(UART3, &USART_InitStructure);

    /* 使能 RXNE 中断，逐字节接收 */
    USART_Interrput_Enable(UART3, USART_INT_RXDNE);
    USART_Enable(UART3);
}

void USART3_SendBuf(uint8_t* buf, uint16_t len)
{
    for (uint16_t i = 0u; i < len; i++)
    {
        while (USART_Flag_Status_Get(UART3, USART_FLAG_TXDE) == RESET);
        UART3->DAT = buf[i];
    }
    while (USART_Flag_Status_Get(UART3, USART_FLAG_TXC) == RESET);
}

void UART3_IRQHandler(void)
{
    /* ---- RXNE: 接收到一个字节 ---- */
    if (USART_Interrupt_Status_Get(UART3, USART_INT_RXDNE) != RESET)
    {
        uint8_t byte = (uint8_t)USART_Data_Receive(UART3);

        if (Usart3_RxCounter == 0u)
        {
            /* 等待帧头 0x57，其余字节丢弃 */
            if (byte == USART3_FRAME_HEAD)
            {
                Usart3_RxBuffer[0] = byte;
                Usart3_RxCounter = 1u;
            }
        }
        else
        {
            Usart3_RxBuffer[Usart3_RxCounter++] = byte;
            if (Usart3_RxCounter >= USART3_PKT_LEN)
            {
                USART_Interrput_Disable(UART3, USART_INT_RXDNE);
                Usart3_RxComplete = 1u;
            }
        }
    }

    /* ---- 错误处理：清除所有错误标志 ---- */
    if ((USART_Flag_Status_Get(UART3, USART_FLAG_OREF) != RESET) ||
        (USART_Flag_Status_Get(UART3, USART_FLAG_NEF)  != RESET) ||
        (USART_Flag_Status_Get(UART3, USART_FLAG_PEF)  != RESET) ||
        (USART_Flag_Status_Get(UART3, USART_FLAG_FEF)  != RESET))
    {
        /* 先读 STS 再读 DAT 以清除所有错误标志 */
        (void)UART3->STS;
        (void)UART3->DAT;
        /* 错误后重置接收计数器，重新同步帧 */
        Usart3_RxCounter = 0u;
    }
}
