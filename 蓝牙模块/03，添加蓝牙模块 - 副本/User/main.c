#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "OLED.h"
#include "PWM.h"
#include "CAR.h"
#include "Serial.h"
#include "KEY.h"
uint16_t Data1;

uint8_t KeyNum;        //?????????????
int8_t Speed;          //??????
int main(void)
{ 
	Car_Init();
	Serial_Init();
	
	while (1)
    {
        KeyNum = Key_GetNum();              //??????
				if (KeyNum == 1) 
				{
					Speed += 20;                    //??????20					
				}

            if (Speed > 100)  
						{
							Speed = -100;
						}
			
		}
}

void USART1_IRQHandler(void)
{
	if (USART_GetITStatus(USART1, USART_IT_RXNE) == SET)
	{
		Data1=USART_ReceiveData(USART1);
		if(Data1==0x30)Car_Stop();
		if(Data1==0x31)Go_Ahead();
		if(Data1==0x32)Go_Back();
		if(Data1==0x33)Turn_Left();
		if(Data1==0x34)Turn_Right();
		if(Data1==0x35)Self_Left();
		if(Data1==0x36)Self_Right();
		USART_ClearITPendingBit(USART1, USART_IT_RXNE);
	}
}