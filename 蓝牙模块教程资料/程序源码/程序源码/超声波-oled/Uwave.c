#include "stm32f10x.h"
#include "Ulave.h"

volatile uint32_t last_distance_cm = 0;
volatile uint8_t  measure_done = 0;

void TIM2_Init(void)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    
    // 开启TIM2时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
    
    TIM_TimeBaseStructure.TIM_Period = 0xFFFF;          // 最大计数值65535
    TIM_TimeBaseStructure.TIM_Prescaler = 71;           // 72MHz / 72 = 1MHz
    TIM_TimeBaseStructure.TIM_ClockDivision = 0;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure);
    
    TIM_Cmd(TIM2, ENABLE);   // 使能TIM2，开始自由计数
}
void GPIO_EXTI_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    EXTI_InitTypeDef EXTI_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;
    
    // 使能GPIOA和AFIO时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_AFIO, ENABLE);
    
    // -------- PA4 (Trig) 推挽输出 --------
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    GPIO_ResetBits(GPIOA, GPIO_Pin_4); // 初始拉低
    
    // -------- PA5 (Echo) 浮空输入，外部中断 --------
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    // 将PA5映射到EXTI5
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOA, GPIO_PinSource5);
    
    // 配置EXTI5为双边沿触发（上升沿和下降沿）
    EXTI_InitStructure.EXTI_Line = EXTI_Line5;
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising_Falling; 
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);
    
    // 设置中断优先级（分组2，抢占2，子优先级0）
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    NVIC_InitStructure.NVIC_IRQChannel = EXTI9_5_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}



// EXTI5中断服务函数（在stm32f10x_it.c中实现，或直接写在此处）
void EXTI9_5_IRQHandler(void)
{
    if(EXTI_GetITStatus(EXTI_Line5) != RESET)
    {
			uint32_t echo_time_us = 0;   // ← 在此处定义局部变量
        if(GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_5) == SET) 
        {
            // ----- 上升沿：清零计数器，开始计时 -----
            TIM_SetCounter(TIM2, 0);
        }
        else
        {
            // ----- 下降沿：读取计数，计算距离 -----
            echo_time_us = TIM_GetCounter(TIM2);
            
            // 无效值过滤（最大58.8ms对应约58800，留一点余量）
            if(echo_time_us > 0 && echo_time_us < 60000)
            {
                // 距离(cm) = 时间(us) * 声速(0.034cm/us) / 2 (往返)
                last_distance_cm = echo_time_us * 0.017; // 注意浮点运算，或使用定点： echo_time_us * 17 / 1000
                // 推荐定点运算提高速度：
                // last_distance_cm = (echo_time_us * 17) / 1000; 
            }
            else
            {
                last_distance_cm = 999; // 超出量程或无效，显示"---"
            }
            
            measure_done = 1;  // 通知主循环有新数据
        }
        EXTI_ClearITPendingBit(EXTI_Line5);
    }
}
// 发送10us高电平触发信号
void HCSR04_Trigger(void)
{
    GPIO_SetBits(GPIOA, GPIO_Pin_4);
    // 精确延时10us（72MHz下简单循环，或使用SysTick）
    uint32_t delay = 720; // 约10us (72次/微秒 * 10)
    while(delay--);
    GPIO_ResetBits(GPIOA, GPIO_Pin_4);
}
