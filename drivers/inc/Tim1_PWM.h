
#ifndef __TIM1_PWM_H__
#define __TIM1_PWM_H__
#include "main.h"

/* CH1 */
#define TIM1_REMAP0_CH1_PORT        GPIOA
#define TIM1_REMAP0_CH1_PIN         GPIO_PIN_8
#define TIM1_REMAP0_CH1_AF          GPIO_AF3_TIM1
/* CH2 */
#define TIM1_REMAP0_CH2_PORT        GPIOA
#define TIM1_REMAP0_CH2_PIN         GPIO_PIN_9
#define TIM1_REMAP0_CH2_AF          GPIO_AF3_TIM1
/* CH3 */
#define TIM1_REMAP0_CH3_PORT        GPIOA
#define TIM1_REMAP0_CH3_PIN         GPIO_PIN_10
#define TIM1_REMAP0_CH3_AF          GPIO_AF3_TIM1


/* CH1N */
#define TIM1_REMAP0_CH1N_PORT       GPIOB
#define TIM1_REMAP0_CH1N_PIN        GPIO_PIN_13
#define TIM1_REMAP0_CH1N_AF         GPIO_AF3_TIM1
/* CH2N */
#define TIM1_REMAP0_CH2N_PORT       GPIOB
#define TIM1_REMAP0_CH2N_PIN        GPIO_PIN_14
#define TIM1_REMAP0_CH2N_AF         GPIO_AF3_TIM1
/* CH3N */
#define TIM1_REMAP0_CH3N_PORT       GPIOB
#define TIM1_REMAP0_CH3N_PIN        GPIO_PIN_15
#define TIM1_REMAP0_CH3N_AF         GPIO_AF3_TIM1


/* PB12 — TIM1_BKIN 刹车输入 */
#define TIM1_BREAK_PORT         GPIOB
#define TIM1_BREAK_PIN          GPIO_PIN_12
#define TIM1_BREAK_AF           GPIO_AF3_TIM1

/* PWM 参数：TIM1时钟128MHz，中心对齐20kHz */
#define PWM_FREQ    20000
#define PWM_PERIOD  3199      /* 128MHz / (2*20000) - 1 */

void Init_Gpio_TIM1_PWM(void);
void Tim1_PWM_Init(void);

#endif
