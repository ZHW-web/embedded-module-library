/**
  ******************************************************************************
  * @file    Serial.h
  * @brief   USART1 —— 上位机通信（接收命令 / 回传状态）
  * @note    PA9 = TX, PA10 = RX, 115200 8N1
  *          这个口同时也是串口 ISP 下载口，BOOT0=0 时正常通信，互不影响
  ******************************************************************************
  */
#ifndef __SERIAL_H
#define __SERIAL_H

#include "stm32f10x.h"

void    Serial_Init(void);

/* 取一行命令（非阻塞）。返回 1 表示收到完整一行，已写入 out */
uint8_t Serial_ReadLine(char *out, uint8_t maxlen);

/* 往上位机打印 */
void    Serial_Printf(const char *fmt, ...);

#endif /* __SERIAL_H */
