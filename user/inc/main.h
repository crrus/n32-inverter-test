
#ifndef __MAIN_H__
#define __MAIN_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "n32g430.h"
#include "n32g430_conf.h"
#include <stdint.h>
#include <string.h>
#include "bsp_delay.h"
#include "GPIO_int.h"
#include "ADC_int.h"
#include "adc_current_sample.h"
#include "Tim1_PWM.h"
#include "Usart2.h"
#include "Usart3.h"
#include "vf_motor_start.h"
#include "lift_test.h"
#include "Fault_Deal.h"



// 主继电器控制
#define MAIN_RELAY_ON()    GPIO_Pins_Set(MAIN_RELAY_PORT, MAIN_RELAY_PIN)
#define MAIN_RELAY_OFF()   GPIO_Pins_Reset(MAIN_RELAY_PORT, MAIN_RELAY_PIN)

// 风扇控制（低电平有效）
#define FAN_ON()           GPIO_Pins_Set(FAN_PORT, FAN_PIN)
#define FAN_OFF()          GPIO_Pins_Reset(FAN_PORT, FAN_PIN)

// 蜂鸣器控制（低电平关闭）
#define BUZZER_ON()        GPIO_Pins_Set(BUZZER_PORT, BUZZER_PIN)
#define BUZZER_OFF()       GPIO_Pins_Reset(BUZZER_PORT, BUZZER_PIN)

// 升降继电器
#define UP_RELAY_ON()      GPIO_Pins_Set(UP_RELAY_PORT, UP_RELAY_PIN)
#define UP_RELAY_OFF()     GPIO_Pins_Reset(UP_RELAY_PORT, UP_RELAY_PIN)

#define DOWN_RELAY_ON()    GPIO_Pins_Set(DOWN_RELAY_PORT, DOWN_RELAY_PIN)
#define DOWN_RELAY_OFF()   GPIO_Pins_Reset(DOWN_RELAY_PORT, DOWN_RELAY_PIN)

extern volatile uint8_t g_spwm_run;













#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H__ */
