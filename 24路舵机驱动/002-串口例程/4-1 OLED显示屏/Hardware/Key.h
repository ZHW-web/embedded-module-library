/**
  ******************************************************************************
  * @file    Key.h
  * @brief   两个板载按键，非阻塞扫描（不 while 等松手，不卡主循环）
  * @note    PB1 = 上一个/下一个，PB11 = 执行；长按 = 急停
  *          每隔 10ms 调一次 Key_Scan()
  ******************************************************************************
  */
#ifndef __KEY_H
#define __KEY_H

#include "stm32f10x.h"

typedef enum {
    KEY_NONE = 0,
    KEY1_SHORT,     /* PB1  短按 */
    KEY2_SHORT,     /* PB11 短按 */
    KEY1_LONG,      /* PB1  长按 */
    KEY2_LONG       /* PB11 长按 */
} KeyEvent;

void     Key_Init(void);
KeyEvent Key_Scan(void);

#endif
