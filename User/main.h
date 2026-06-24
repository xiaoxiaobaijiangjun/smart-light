#ifndef __MAIN_H
#define __MAIN_H

#include "stm32f4xx.h"
#include "stm32f4xx_conf.h"
#include <stdint.h>

extern volatile uint8_t manualMode;
extern volatile uint8_t ledOn;

void SystemClock_Config(void);
void GPIO_Init(void);
void EXTI_Init(void);
void ADC_Init(void);
void PWM_Init(void);
void USART2_Init(void);
void I2C1_Init(void);

uint32_t ADC_Read(void);
void USART2_Send(const char *str);

#endif
