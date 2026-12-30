/**
  ******************************************************************************
  * @file    Key.c
  * @brief   非阻塞按键扫描
  ******************************************************************************
  */
#include "Key.h"

#define KEY1_PIN      GPIO_Pin_1
#define KEY2_PIN      GPIO_Pin_11

#define KEY_DEB_CNT   3      /* 3 次 × 10ms = 30ms 消抖 */
#define KEY_LONG_CNT  100    /* 100 次 = 1000ms 长按 */
#define KEY_CNT_MAX   250

static uint8_t k1_cnt = 0;
static uint8_t k2_cnt = 0;

void Key_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;
    GPIO_InitStructure.GPIO_Pin   = KEY1_PIN | KEY2_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
}

/**
  * @brief  扫一次，返回事件（松手时才判定，按多久算多久）
  * @note   必须每 10ms 左右调用一次，间隔变了长按阈值就不准
  */
KeyEvent Key_Scan(void)
{
    KeyEvent evt = KEY_NONE;

    /* PB1 */
    if (GPIO_ReadInputDataBit(GPIOB, KEY1_PIN) == 0) {
        if (k1_cnt < KEY_CNT_MAX) k1_cnt++;
    } else {
        if (k1_cnt >= KEY_DEB_CNT) {
            evt = (k1_cnt >= KEY_LONG_CNT) ? KEY1_LONG : KEY1_SHORT;
        }
        k1_cnt = 0;
    }

    /* PB11 */
    if (GPIO_ReadInputDataBit(GPIOB, KEY2_PIN) == 0) {
        if (k2_cnt < KEY_CNT_MAX) k2_cnt++;
    } else {
        if (k2_cnt >= KEY_DEB_CNT) {
            if (evt == KEY_NONE) {
                evt = (k2_cnt >= KEY_LONG_CNT) ? KEY2_LONG : KEY2_SHORT;
            }
        }
        k2_cnt = 0;
    }

    return evt;
}
