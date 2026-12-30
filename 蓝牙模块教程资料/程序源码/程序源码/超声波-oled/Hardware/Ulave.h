#ifndef __ULAVE_H_
#define __ULAVE_H_


#include "stm32f10x.h"

extern volatile uint32_t last_distance_cm;
extern volatile uint8_t  measure_done;

void GPIO_EXTI_Init(void);
void TIM2_Init(void);
void HCSR04_Trigger(void);

#endif
