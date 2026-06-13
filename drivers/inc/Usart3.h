#ifndef __USART3_H__
#define __USART3_H__

#include "main.h"

#define USART3_PKT_LEN       10u
#define USART3_FRAME_HEAD    0x68u

extern volatile uint8_t  Usart3_RxComplete;
extern uint8_t           Usart3_RxBuffer[USART3_PKT_LEN];
extern volatile uint8_t  Usart3_RxCounter;

void USART3_Init(void);
void USART3_SendBuf(uint8_t* buf, uint16_t len);

#endif
