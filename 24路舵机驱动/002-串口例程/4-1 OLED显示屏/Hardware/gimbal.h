/**
  ******************************************************************************
  * @file    gimbal.h
  * @brief   两轴云台驱动（底盘 360° 连续旋转 + 俯仰 180° 位置舵机）
  * @note    适配江协科技工程结构：延时统一用 System/Delay.c 的 Delay_ms，
  *          不要在本文件之外的模块里再定义 SysTick_Handler（stm32f10x_it.c 已有）。
  *
  *  ★ 两种舵机语义完全不同：
  *     360° 连续旋转：P1500 停，P<1500 反转，P>1500 正转，偏差越大越快，不写回 1500 不停
  *     180° 位置舵机：P = 目标角度，T = 到位时间
  ******************************************************************************
  */
#ifndef __GIMBAL_H
#define __GIMBAL_H

#include "stm32f10x.h"

/* ---------------- 舵机编号（= ZL-IS2 板上 0~23 的丝印序号） ---------------- */
#define GIMBAL_PAN_ID       0          /* 底盘 */
#define GIMBAL_TILT_ID      1          /* 俯仰 */

/* ---------------- 连续旋转舵机（底盘） ---------------- */
#define PAN_STOP_PWM        1500       /* 停转中位 */
#define PAN_DEADBAND        30         /* 停转死区 ±us，实测微调 */
#define PAN_FULL_DPS        180        /* 满偏转速 °/s ★必须实测标定 */
#define PAN_FULL_OFFSET     500        /* 满速时相对 1500 的偏差 */

/* ---------------- 位置舵机（俯仰） ---------------- */
#define TILT_PWM_MIN        600        /* 0°   ★按实物标定 */
#define TILT_PWM_MAX        2400       /* 180° ★按实物标定 */
#define TILT_PWM_CENTER     1500       /* 90°  */
#define TILT_SAFE_MIN       10         /* 软限位，防撞机械结构 */
#define TILT_SAFE_MAX       170

void    gimbal_init(uint32_t baud);

/* 底盘：速度控制，pct = -100..100，0 = 停 */
void    gimbal_pan_speed(int16_t pct);
void    gimbal_pan_stop(void);

/* 底盘：开环转到某个角度（无反馈，靠时间估算） */
void    gimbal_pan_turn(int16_t deg, uint8_t speed_pct);

/* 俯仰 */
void    gimbal_tilt_pwm(uint16_t pwm, uint16_t ms);
void    gimbal_tilt_deg(uint8_t deg);
void    gimbal_tilt_center(void);

/* 组合 */
void    gimbal_center(void);
void    gimbal_estop(void);                              /* 真急停：底盘显式回 1500 */
void    gimbal_scan(uint8_t from_deg, uint8_t to_deg,
                    uint16_t period_ms, uint8_t times);

/* 动作组（zide 里编好，存在控制板） */
void    gimbal_group(uint8_t g);
void    gimbal_groups(uint8_t from, uint8_t to, uint8_t times);

#endif /* __GIMBAL_H */
