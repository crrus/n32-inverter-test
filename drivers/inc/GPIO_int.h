#ifndef __GPIO_INT_H__
#define __GPIO_INT_H__


#define JTDI_PORT    GPIOA
#define JTDIS_CLK    RCC_AHB_PERIPH_GPIOA
#define JTDI_PIN     GPIO_PIN_15

//主继电器
#define MAIN_RELAY_PORT GPIOA
#define MAIN_RELAY_PIN GPIO_PIN_1

//风扇
#define FAN_PORT GPIOA
#define FAN_PIN GPIO_PIN_0

//蜂鸣器
#define BUZZER_PORT GPIOB
#define BUZZER_PIN GPIO_PIN_5

//继电器升
#define UP_RELAY_PORT GPIOA
#define UP_RELAY_PIN GPIO_PIN_15

//继电器降
#define DOWN_RELAY_PORT GPIOB
#define DOWN_RELAY_PIN GPIO_PIN_9


void GPIO_LED_Init(void);
void Init_HOST_JDQ(void);
void ADC_GPIO_Init(void);
void VFO_GPIO_Init(void);
void USART3_GPIO_Init(void);
#endif
