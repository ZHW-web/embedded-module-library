#include "stm32f10x.h"
#include "PWM.h"

void Motor_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    
    GPIO_InitTypeDef GPIO_InitStructure;
    
    // ???????????(PA4, PA5)
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4 | GPIO_Pin_5;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    // ???????????(PA6, PA7)
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    PWM_Init();
}

// ??????A(??PWM??A)
void Motor_SetSpeedA(int8_t Speed)
{
    if (Speed > 0)
    {
        GPIO_SetBits(GPIOA, GPIO_Pin_4);   // ????
        GPIO_ResetBits(GPIOA, GPIO_Pin_5);
        PWM_SetCompareA(Speed);            // ??PWM??A
    }
    else if (Speed == 0)
    {
        GPIO_SetBits(GPIOA, GPIO_Pin_4);
        GPIO_SetBits(GPIOA, GPIO_Pin_5);   // ??
        PWM_SetCompareA(0);
    }
    else
    {
        GPIO_ResetBits(GPIOA, GPIO_Pin_4);
        GPIO_SetBits(GPIOA, GPIO_Pin_5);   // ????
        PWM_SetCompareA(-Speed);
    }
}

// ??????B(??PWM??B)
void Motor_SetSpeedB(int8_t Speed)
{
    if (Speed > 0)
    {
        GPIO_SetBits(GPIOA, GPIO_Pin_6);   // ????
        GPIO_ResetBits(GPIOA, GPIO_Pin_7);
        PWM_SetCompareB(Speed);            // ??PWM??B
    }
    else if (Speed == 0)
    {
        GPIO_SetBits(GPIOA, GPIO_Pin_6);
        GPIO_SetBits(GPIOA, GPIO_Pin_7);   // ??
        PWM_SetCompareB(0);
    }
    else
    {
        GPIO_ResetBits(GPIOA, GPIO_Pin_6);
        GPIO_SetBits(GPIOA, GPIO_Pin_7);   // ????
        PWM_SetCompareB(-Speed);
    }
}

// ??????????(?????)
void Motor_SetLeftSpeed(int8_t Speed)
{
    Motor_SetSpeedA(Speed);
}

// ??????????(?????)
void Motor_SetRightSpeed(int8_t Speed)
{
    Motor_SetSpeedB(Speed);
}
