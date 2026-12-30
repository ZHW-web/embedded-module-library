#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "OLED.h"
#include "INA226.h"
#include "MyI2C.h"




uint32_t ShuntVoltage=0, BusVoltage=0, Current=0, Power=0;			//定义用于存放各个数据的变量


int main(void)
{
	Delay_ms(2000);//上电延时
	
	/*模块初始化*/
	MyI2C_Init();
	OLED_Init();	
	INA226_Init();
	
	Delay_ms(1000);//初始化延时
	
	while (1)
	{
		ShuntVoltage = INA226_GetShuntVoltage();Delay_ms(50);
		BusVoltage = INA226_GetBusVoltage();Delay_ms(50);
		Current = INA226_GetCurrent();Delay_ms(50);
		Power = INA226_GetPower();
		
		OLED_ShowString(1,1,"ShuntV:");OLED_ShowSignedNum(1,9,ShuntVoltage,6);//单位mV，由于OLED行限制，单位暂不显示
		OLED_ShowString(2,1,"BusV:");OLED_ShowSignedNum(2,9,BusVoltage,6);//单位mV
		OLED_ShowString(3,1,"Current:");OLED_ShowSignedNum(3,9,Current,6);//单位mA
		OLED_ShowString(4,1,"Power:");OLED_ShowSignedNum(4,9,Power,6);//单位mW
		
		Delay_ms(1000);
	}
}














