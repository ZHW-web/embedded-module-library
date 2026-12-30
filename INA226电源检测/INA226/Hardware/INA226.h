#ifndef __INA226_H
#define __INA226_H



void INA226_Init(void);
	
uint32_t INA226_GetShuntVoltage(void);
uint32_t INA226_GetBusVoltage(void);
uint32_t INA226_GetCurrent(void);
uint32_t INA226_GetPower(void);


#endif
