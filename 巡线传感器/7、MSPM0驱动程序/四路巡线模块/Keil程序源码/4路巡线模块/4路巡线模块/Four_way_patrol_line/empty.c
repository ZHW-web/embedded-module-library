#include "board.h"
#include "stdio.h"

char buf[50] = {'\0'};

int main(void)
{
	unsigned int LineL1 = 1, LineL2 = 1, LineR1 = 1, LineR2 = 1;//四路巡线模块初始值
	board_init();//相关初始化
	sprintf(buf,"Four_way patrol line\n");//四路巡线模块
	uart0_send_string(buf);//串口发送函数
    while (1) 
    {                      
			LineL1 = DL_GPIO_readPins(LineWalk_L1_PORT, LineWalk_L1_PIN_27_PIN) > 0 ? 1 : 0;//读取左一
			LineL2 = DL_GPIO_readPins(LineWalk_L2_PORT, LineWalk_L2_PIN_26_PIN) > 0 ? 1 : 0;//读取左二
			LineR1 = DL_GPIO_readPins(LineWalk_R1_PORT, LineWalk_R1_PIN_24_PIN) > 0 ? 1 : 0;//读取右一
			LineR2 = DL_GPIO_readPins(LineWalk_R2_PORT, LineWalk_R2_PIN_25_PIN) > 0 ? 1 : 0;//读取右二		
			sprintf(buf,"LineL1 = %d,LineL2 = %d,LineR1 = %d,LineR2 = %d\n",LineL1,LineL2,LineR1,LineR2);		
			uart0_send_string(buf);//串口发送函数
			delay_ms(300);
		}
}
