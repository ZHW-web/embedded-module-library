/**
  ******************************************************************************
  * @file    Serial.c
  * @brief   USART1 上位机通信：中断收 + 环形缓冲 + 按行切分
  ******************************************************************************
  */
#include "Serial.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#define RX_BUF_SIZE   64

static volatile uint8_t s_rx_buf[RX_BUF_SIZE];
static volatile uint8_t s_rx_head = 0;
static volatile uint8_t s_rx_tail = 0;

void Serial_Init(void)
{
    GPIO_InitTypeDef  GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef  NVIC_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1 | RCC_APB2Periph_GPIOA, ENABLE);

    /* PA9 = TX 复用推挽 */
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* PA10 = RX 浮空输入 */
    GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    USART_InitStructure.USART_BaudRate            = 115200;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Tx | USART_Mode_Rx;
    USART_Init(USART1, &USART_InitStructure);

    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);

    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    NVIC_InitStructure.NVIC_IRQChannel                   = USART1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    USART_Cmd(USART1, ENABLE);
}

/* 接收中断：只管入队，不做解析 */
void USART1_IRQHandler(void)
{
    if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET) {
        uint8_t ch   = (uint8_t)USART_ReceiveData(USART1);
        uint8_t next = (uint8_t)((s_rx_head + 1) % RX_BUF_SIZE);
        if (next != s_rx_tail) {          /* 满了就丢，不覆盖旧数据 */
            s_rx_buf[s_rx_head] = ch;
            s_rx_head = next;
        }
        USART_ClearITPendingBit(USART1, USART_IT_RXNE);
    }
}

/**
  * @brief  取一行，'\n' 或 '\r' 结尾都算
  * @retval 1 = 取到一行；0 = 还没凑够
  */
uint8_t Serial_ReadLine(char *out, uint8_t maxlen)
{
    static uint8_t len = 0;
    uint8_t ch;

    while (s_rx_tail != s_rx_head) {
        ch = s_rx_buf[s_rx_tail];
        s_rx_tail = (uint8_t)((s_rx_tail + 1) % RX_BUF_SIZE);

        if (ch == '\n' || ch == '\r') {
            if (len == 0) continue;        /* 空行忽略 */
            out[len] = '\0';
            len = 0;
            return 1;
        }

        if (len < (uint8_t)(maxlen - 1)) {
            out[len++] = (char)ch;
        } else {
            len = 0;                       /* 超长直接丢弃整行 */
        }
    }
    return 0;
}

void Serial_Printf(const char *fmt, ...)
{
    char buf[80];
    va_list ap;
    const char *p;

    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);
    va_end(ap);

    for (p = buf; *p; p++) {
        while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
        USART_SendData(USART1, (uint8_t)(*p));
    }
    while (USART_GetFlagStatus(USART1, USART_FLAG_TC) == RESET);
}
