#ifndef __USART2_H__
#define __USART2_H__

#include "main.h"

/* USART2 配置 — 参考官方示例 main.h _USART1_UART4_ 段的 USARTz 定义 */
#define USART2_BAUDRATE      1200
#define USART2_PKT_LEN       10u
#define USART2_FRAME_HEAD    0x68u

#define USART2_PERIPH        USART2
#define USART2_GPIO          GPIOA
#define USART2_TX_PIN        GPIO_PIN_2
#define USART2_RX_PIN        GPIO_PIN_3
#define USART2_TX_AF         GPIO_AF5_USART2
#define USART2_RX_AF         GPIO_AF5_USART2

extern volatile uint8_t  Usart2_RxComplete;
extern uint8_t           Usart2_RxBuffer[USART2_PKT_LEN];
extern volatile uint8_t  Usart2_RxCounter;

void USART2_GPIO_Init(void);
void USART2_Init(void);
void USART2_SendBuf(uint8_t* buf, uint16_t len);

#endif
