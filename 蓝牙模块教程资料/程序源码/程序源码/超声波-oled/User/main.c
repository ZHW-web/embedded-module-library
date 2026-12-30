#include "stm32f10x.h"
#include "Delay.h"
#include "OLED.h"
#include "Ulave.h"      // 注意文件名统一（之前是Ulave.h？请确认）

extern volatile uint8_t  measure_done;
extern volatile uint32_t last_distance_cm;

int main(void)
{
    TIM2_Init();
    GPIO_EXTI_Init();
    OLED_Init();

    // 固定标题（第1行，第1列开始）
    OLED_ShowString(1, 1, "Distance:");

    while(1)
    {
        HCSR04_Trigger();

        uint32_t timeout = 0;
        while(measure_done == 0 && timeout < 300000) timeout++;

				if(timeout >= 300000)   // 超时未完成测量
				{
						last_distance_cm = 9999;   // 标记无效
						measure_done = 0;          // 复位标志（也可不清）
				}
				else
				{
						measure_done = 0;          // 正常完成，清除标志
				}

				  if(last_distance_cm <= 1000)   // 有效值
        {
            char buf[12];
            sprintf(buf, "%4d cm", last_distance_cm);
            OLED_ShowString(2, 1, buf);
        }
        else
        {
            OLED_ShowString(2, 1, "--- cm");
        }

        Delay_ms(200);
    }
}
