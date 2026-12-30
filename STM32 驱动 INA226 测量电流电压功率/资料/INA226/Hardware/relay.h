#ifndef __RELAY_H
#define __RELAY_H

#include "stm32f10x.h"

// 继电器控制引脚 PA1
#define RELAY_GPIO_PROT    GPIOA
#define RELAY_GPIO_PIN     GPIO_Pin_1
#define RELAY_CLK          RCC_APB2Periph_GPIOA

// 根据实际电路：低电平吸合，高电平断开（若相反请交换 ON/OFF 定义）
#define RELAY_ON         GPIO_SetBits(RELAY_GPIO_PROT, RELAY_GPIO_PIN)  //GPIO_ResetBits(RELAY_GPIO_PROT, RELAY_GPIO_PIN)
#define RELAY_OFF        GPIO_ResetBits(RELAY_GPIO_PROT, RELAY_GPIO_PIN)  //GPIO_SetBits(RELAY_GPIO_PROT, RELAY_GPIO_PIN)

void RELAY_Init(void);

#endif
