/**
  ******************************************************************************
  * @file    is2_ctl.h
  * @brief   ZL-IS2 24 路舵机控制器 —— 串口指令驱动（主控侧）
  * @note    平台：STM32F103（标准外设库 V3.5）
  *          接线：主控 USART2_TX(PA2) -> 控制板用户串口 RX
  *                主控 USART2_RX(PA3) <- 控制板用户串口 TX
  *                GND <-> GND（必须共地）
  *          默认 115200 8N1，控制板端可用 $UBRS:1,9600! 修改
  ******************************************************************************
  */
#ifndef __IS2_CTL_H
#define __IS2_CTL_H

#include "stm32f10x.h"

/* 单个关节：id = 板上丝印 0~23，pwm = 500~2500，ms = 到位时间 */
typedef struct {
    uint8_t  id;
    uint16_t pwm;
    uint16_t ms;
} is2_joint_t;

void is2_init(uint32_t baud);

/* 底层：发原始字符串（自动补齐结尾 '!'，若已有则不重复） */
void is2_send(const char *cmd);

/* 单个舵机：#005P1500T1000! */
void is2_servo(uint8_t id, uint16_t pwm, uint16_t ms);

/* 多舵机同步：{#000P1500T500!#001P0900T500!}  n <= 24 */
void is2_servo_sync(const is2_joint_t *j, uint8_t n);

/* 调用一个动作组：$DGS:3! */
void is2_action(uint8_t group);

/* 调用连续动作组：$DGT:0-10,1!   times = 0 表示无限循环 */
void is2_action_range(uint8_t from, uint8_t to, uint8_t times);

/* 组合组：$DKT:1,5! */
void is2_action_combo(uint8_t combo, uint8_t times);

/* 停在当前位置 */
void is2_stop(void);
void is2_stop_one(uint8_t id);

/* 设置舵机偏差（±500） */
void is2_bias(uint8_t id, int16_t bias);

/* 软件复位 */
void is2_reset(void);

/* 开机自动执行（写入控制器存储，慎用：会覆盖上次的） */
void is2_boot_cmd(const char *cmd);

#endif /* __IS2_CTL_H */
