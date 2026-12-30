/**
  ******************************************************************************
  * @file    is2_ctl.c
  * @brief   ZL-IS2 24 路舵机控制器 —— 串口指令驱动实现
  * @note    USART2 (PA2/PA3)。如需改到 USART1/USART3，只改本文件里 4 处即可。
  ******************************************************************************
  */
#include "is2_ctl.h"
#include <stdio.h>
#include <string.h>

#define IS2_USART          USART2
#define IS2_USART_CLK      RCC_APB1Periph_USART2
#define IS2_GPIO_CLK       RCC_APB2Periph_GPIOA
#define IS2_GPIO           GPIOA
#define IS2_TX_PIN         GPIO_Pin_2
#define IS2_RX_PIN         GPIO_Pin_3

static char s_buf[560];   /* 24 关节同步约 24*17 = 408 字节 */

/**
  * @brief  初始化与控制板通信的串口
  * @param  baud: 波特率，与控制板用户串口一致（出厂 115200）
  */
void is2_init(uint32_t baud)
{
    GPIO_InitTypeDef  GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;

    RCC_APB2PeriphClockCmd(IS2_GPIO_CLK, ENABLE);
    RCC_APB1PeriphClockCmd(IS2_USART_CLK, ENABLE);

    /* TX 复用推挽 */
    GPIO_InitStructure.GPIO_Pin   = IS2_TX_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_Init(IS2_GPIO, &GPIO_InitStructure);

    /* RX 浮空输入 */
    GPIO_InitStructure.GPIO_Pin  = IS2_RX_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(IS2_GPIO, &GPIO_InitStructure);

    USART_InitStructure.USART_BaudRate            = baud;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(IS2_USART, &USART_InitStructure);

    USART_Cmd(IS2_USART, ENABLE);
}

/**
  * @brief  发送字符串，自动补结尾 '!'
  * @note   指令必须以 '!' 结尾，否则控制器不解析
  */
void is2_send(const char *cmd)
{
    const char *p = cmd;
    while (*p) {
        while (USART_GetFlagStatus(IS2_USART, USART_FLAG_TXE) == RESET);
        USART_SendData(IS2_USART, (uint8_t)(*p++));
    }
    if (cmd[0] && p[-1] != '!') {
        while (USART_GetFlagStatus(IS2_USART, USART_FLAG_TXE) == RESET);
        USART_SendData(IS2_USART, (uint8_t)'!');
    }
    while (USART_GetFlagStatus(IS2_USART, USART_FLAG_TC) == RESET);
}

void is2_servo(uint8_t id, uint16_t pwm, uint16_t ms)
{
    sprintf(s_buf, "#%03uP%04uT%04u!", (unsigned)id, (unsigned)pwm, (unsigned)ms);
    is2_send(s_buf);
}

void is2_servo_sync(const is2_joint_t *j, uint8_t n)
{
    int len = 0;
    uint8_t i;
    if (n == 0 || n > 24) return;

    len += sprintf(s_buf + len, "{");
    for (i = 0; i < n; i++) {
        len += sprintf(s_buf + len, "#%03uP%04uT%04u!",
                       (unsigned)j[i].id, (unsigned)j[i].pwm, (unsigned)j[i].ms);
    }
    len += sprintf(s_buf + len, "}");
    is2_send(s_buf);
}

void is2_action(uint8_t group)
{
    sprintf(s_buf, "$DGS:%u", (unsigned)group);
    is2_send(s_buf);
}

void is2_action_range(uint8_t from, uint8_t to, uint8_t times)
{
    sprintf(s_buf, "$DGT:%u-%u,%u", (unsigned)from, (unsigned)to, (unsigned)times);
    is2_send(s_buf);
}

void is2_action_combo(uint8_t combo, uint8_t times)
{
    sprintf(s_buf, "$DKT:%u,%u", (unsigned)combo, (unsigned)times);
    is2_send(s_buf);
}

void is2_stop(void)
{
    is2_send("$DST");
}

void is2_stop_one(uint8_t id)
{
    sprintf(s_buf, "$DST:%u", (unsigned)id);
    is2_send(s_buf);
}

void is2_bias(uint8_t id, int16_t bias)
{
    if (bias < -500) bias = -500;
    if (bias >  500) bias =  500;
    if (bias >= 0) sprintf(s_buf, "#%03uPSCK+%03d", (unsigned)id, (int)bias);
    else           sprintf(s_buf, "#%03uPSCK-%03d", (unsigned)id, (int)(-bias));
    is2_send(s_buf);
}

void is2_reset(void)
{
    is2_send("$RST");
}

void is2_boot_cmd(const char *cmd)
{
    sprintf(s_buf, "<%s>", cmd);
    is2_send(s_buf);
}
