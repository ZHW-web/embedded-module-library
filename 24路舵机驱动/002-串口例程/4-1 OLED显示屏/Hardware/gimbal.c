/**
  ******************************************************************************
  * @file    gimbal.c
  * @brief   两轴云台驱动实现（江协工程结构，延时用 Delay_ms）
  ******************************************************************************
  */
#include "gimbal.h"
#include "is2_ctl.h"
#include "Delay.h"
#include <stdio.h>

void gimbal_init(uint32_t baud)
{
    is2_init(baud);
    Delay_ms(500);   /* 等 ZL-IS2 固件启动完成 */
}

/* ================= 底盘：连续旋转 ================= */

void gimbal_pan_speed(int16_t pct)
{
    int32_t off;

    if (pct == 0) { gimbal_pan_stop(); return; }
    if (pct >  100) pct =  100;
    if (pct < -100) pct = -100;

    off = (int32_t)PAN_FULL_OFFSET * pct / 100;

    /* 越过死区，否则下了指令也不转 */
    if (off > 0 && off < (int32_t)PAN_DEADBAND)  off = PAN_DEADBAND;
    if (off < 0 && off > -(int32_t)PAN_DEADBAND) off = -PAN_DEADBAND;

    is2_servo(GIMBAL_PAN_ID, (uint16_t)(PAN_STOP_PWM + off), 0);
}

void gimbal_pan_stop(void)
{
    is2_servo(GIMBAL_PAN_ID, PAN_STOP_PWM, 100);
}

/**
  * @brief  底盘开环转到指定角度
  * @note   纯时间估算，无编码器。每次调用都可能累积误差，
  *         转多了要用限位开关/视觉特征重新归零。
  *         注意：内部有阻塞延时，执行期间按键和串口都不会响应。
  */
void gimbal_pan_turn(int16_t deg, uint8_t speed_pct)
{
    uint32_t ms_total, chunk, dps;
    uint16_t pwm;
    int32_t  adeg;
    int16_t  d = deg;

    if (d == 0) { gimbal_pan_stop(); return; }
    if (speed_pct < 10)  speed_pct = 10;
    if (speed_pct > 100) speed_pct = 100;

    adeg = (d > 0) ? d : -d;
    pwm  = (d > 0) ? (uint16_t)(PAN_STOP_PWM + PAN_FULL_OFFSET * speed_pct / 100)
                   : (uint16_t)(PAN_STOP_PWM - PAN_FULL_OFFSET * speed_pct / 100);

    dps = (uint32_t)PAN_FULL_DPS * speed_pct / 100;
    if (dps == 0) { gimbal_pan_stop(); return; }

    ms_total = (uint32_t)(adeg * 1000 / (int32_t)dps);

    /* 单条指令 time 最大 9999，超了分段发 */
    while (ms_total > 0) {
        chunk = (ms_total > 9000) ? 9000 : ms_total;
        is2_servo(GIMBAL_PAN_ID, pwm, (uint16_t)chunk);
        Delay_ms(chunk + 30);
        ms_total -= chunk;
    }

    gimbal_pan_stop();
}

/* ================= 俯仰：位置舵机 ================= */

static uint16_t tilt_deg_to_pwm(uint8_t deg)
{
    uint32_t pwm;
    if (deg > 180) deg = 180;
    pwm = (uint32_t)TILT_PWM_MIN
        + ((uint32_t)(TILT_PWM_MAX - TILT_PWM_MIN) * deg + 90) / 180;
    if (pwm < TILT_PWM_MIN) pwm = TILT_PWM_MIN;
    if (pwm > TILT_PWM_MAX) pwm = TILT_PWM_MAX;
    return (uint16_t)pwm;
}

void gimbal_tilt_pwm(uint16_t pwm, uint16_t ms)
{
    if (pwm < TILT_PWM_MIN) pwm = TILT_PWM_MIN;
    if (pwm > TILT_PWM_MAX) pwm = TILT_PWM_MAX;
    is2_servo(GIMBAL_TILT_ID, pwm, ms);
}

static void tilt_deg_ms(uint8_t deg, uint16_t ms)
{
    if (deg < TILT_SAFE_MIN) deg = TILT_SAFE_MIN;
    if (deg > TILT_SAFE_MAX) deg = TILT_SAFE_MAX;
    gimbal_tilt_pwm(tilt_deg_to_pwm(deg), ms);
}

void gimbal_tilt_deg(uint8_t deg)
{
    tilt_deg_ms(deg, 800);
}

void gimbal_tilt_center(void)
{
    gimbal_tilt_pwm(TILT_PWM_CENTER, 800);
}

/* ================= 组合动作 ================= */

void gimbal_center(void)
{
    gimbal_pan_stop();
    gimbal_tilt_center();
}

/**
  * @brief  真急停
  * @note   必须显式把底盘写回 1500。$DST! 只是"保持当前 PWM"，
  *         连续旋转舵机保持 1300 会一直转，停不住。
  */
void gimbal_estop(void)
{
    is2_servo(GIMBAL_PAN_ID, PAN_STOP_PWM, 0);
    is2_stop();
}

void gimbal_scan(uint8_t from_deg, uint8_t to_deg, uint16_t period_ms, uint8_t times)
{
    uint8_t i;
    if (times == 0) times = 1;
    if (period_ms < 100) period_ms = 100;

    for (i = 0; i < times; i++) {
        tilt_deg_ms(from_deg, period_ms);
        Delay_ms(period_ms + 100);
        tilt_deg_ms(to_deg, period_ms);
        Delay_ms(period_ms + 100);
    }
}

void gimbal_group(uint8_t g)
{
    is2_action(g);
}

void gimbal_groups(uint8_t from, uint8_t to, uint8_t times)
{
    is2_action_range(from, to, times);
}
