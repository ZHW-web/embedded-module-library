#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "OLED.h"
#include "INA226.h"
#include "MyI2C.h"
#include "relay.h"



uint32_t ShuntVoltage=0, BusVoltage=0, Current=0, Power=0;			//定义用于存放各个数据的变量


//// 电压阈值（单位：mV）
//#define VOLTAGE_OFF_THRESHOLD   11000   // 低于 11.0V 时断开
//#define VOLTAGE_ON_THRESHOLD    11500   // 高于 11.5V 时重新闭合（滞回）


// 电压阈值（单位：mV）
#define VOLTAGE_OFF_THRESHOLD   3300   // 低于 3.3V 开始计时
#define VOLTAGE_ON_THRESHOLD    3400   // 高于 3.4V 恢复闭合（滞回）

// 延时断电时间（秒）
#define POWER_OFF_DELAY_SEC     10




int main(void)
{
	
	uint8_t low_voltage_counter = 0;   // 电压偏低持续时间计数器（秒）
	
	
	Delay_ms(4000);//上电延时
	
	/*模块初始化*/
	MyI2C_Init();
	OLED_Init();	
	INA226_Init();
	RELAY_Init();
	
	Delay_ms(1000);//初始化延时
	
	
	    // 读取初始电压，设置继电器初始状态（可选）
    BusVoltage = INA226_GetBusVoltage();
    if (BusVoltage >= VOLTAGE_ON_THRESHOLD)
        RELAY_ON;
    else
        RELAY_OFF;
	

	
	while (1)
	{
		ShuntVoltage = INA226_GetShuntVoltage();Delay_ms(50);
		BusVoltage = INA226_GetBusVoltage();Delay_ms(50);
		Current = INA226_GetCurrent();Delay_ms(50);
		Power = INA226_GetPower();
		
		
//		 // 电压自动控制逻辑（滞回）
//        if (BusVoltage < VOLTAGE_OFF_THRESHOLD)
//        {
//            // 电压过低：断开继电器
//            RELAY_OFF;
//        }
//        else if (BusVoltage > VOLTAGE_ON_THRESHOLD)
//        {
//            // 电压恢复到安全值：闭合继电器
//            RELAY_ON;
//        }
//        // 如果电压在 11.0V ~ 11.5V 之间，保持继电器原有状态不变
		
		
		
		// ----- 电压控制逻辑：低于 3.3V 开始计时，持续 10 秒后断开 -----
        if (BusVoltage < VOLTAGE_OFF_THRESHOLD)
        {
            // 电压偏低，计数器累加（达到 POWER_OFF_DELAY_SEC 秒后断开）
            if (low_voltage_counter < POWER_OFF_DELAY_SEC)
                low_voltage_counter++;
            
            if (low_voltage_counter >= POWER_OFF_DELAY_SEC)
            {
                RELAY_OFF;   // 电压持续偏低超过设定时间，断开继电器
            }
        }
        else if (BusVoltage >= VOLTAGE_ON_THRESHOLD)
        {
            // 电压恢复到安全值，清零计数器并闭合继电器
            low_voltage_counter = 0;
            RELAY_ON;
        }
        else
        {
            // 电压在 3.3V ~ 3.4V 之间（滞回区），保持原状态，但不清零计数器
            // 注意：如果电压刚恢复到 3.3V~3.4V 但尚未达到恢复阈值，
            //       计数器不清零，但也不会继续累加（避免反复通断）
        }
				
		
		OLED_ShowString(1,1,"ShuntV:");OLED_ShowSignedNum(1,9,ShuntVoltage,6);//单位mV，由于OLED行限制，单位暂不显示
		OLED_ShowString(2,1,"BusV:");OLED_ShowSignedNum(2,9,BusVoltage,6);//单位mV
		OLED_ShowString(3,1,"Current:");OLED_ShowSignedNum(3,9,Current,6);//单位mA
		OLED_ShowString(4,1,"Power:");OLED_ShowSignedNum(4,9,Power,6);//单位mW
		
		Delay_ms(1000);
	}
}














