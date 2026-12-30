/**
  ******************************************************************************
  * @file    main.c
  * @brief   两轴云台主控（STM32F103C8T6 + 0.96" OLED）
  * @note    输入源三个，全部汇到同一个动作入口，谁也不会打架：
  *            1. 板载按键 PB1 / PB11      —— 现场演示用
  *            2. 上位机 USART1            —— 电脑串口调试助手发文本命令
  *            3. 以后接视觉板             —— 走同一个 USART1，协议不变
  *
  *  外设分配：
  *            USART1  PA9/PA10  -> 上位机（也是串口 ISP 下载口）
  *            USART2  PA2/PA3   -> ZL-IS2 舵机控制板
  *            OLED    PB6/PB7   -> 软件 I2C，SCL/SDA
  *            KEY     PB1/PB11  -> 上拉，按下为低
  *            LED     PC13      -> 低电平亮
  *
  *  按键操作说明：
  *            PB11 短按 = 换下一个动作，序号 +1，OLED 第 2 行同步
  *            PB1  短按 = 执行当前动作，只执行一次
  *                       执行完锁住（OLED 显示 DONE），再按 PB1 无效
  *                       必须再按 PB11 换动作才解锁（显示恢复 READY）
  *            任一长按 1s = 急停，同时解锁
  *
  *  想让同一个动作能连按：把下面的 LOCK_AFTER_RUN 改成 0
  *
  *  上位机命令（结尾 \r 或 \n 都行）：
  *            G3          执行动作组 G0003
  *            T120        俯仰到 120°
  *            L-90        底盘左转 90°（正数右转）
  *            V30         底盘以 30% 速度持续转（0 停）
  *            P 0 1300    直接指定 0 号舵机 PWM（调试用）
  *            C           回中
  *            S           急停
  *            ?           回读状态
  ******************************************************************************
  */
#include "stm32f10x.h"
#include "Delay.h"
#include "OLED.h"
#include "Key.h"
#include "Serial.h"
#include "is2_ctl.h"
#include "gimbal.h"
#include <stdio.h>
#include <string.h>

/* ---------------- 运行状态（给 OLED 显示用） ---------------- */
static uint8_t  g_tilt_deg = 90;    /* 俯仰角 */
static int16_t  g_pan_speed = 0;    /* 底盘速度设定 */
static uint16_t g_run_cnt = 0;      /* 执行次数 */
static uint8_t  g_src_serial = 0;   /* 1 = 上一次来自上位机 */

/* ---------------- 动作表：动作内容全部存在舵机板 Flash 里 ----------------
 * 动作内容由上位机「动作编辑器」下载到舵机板的 Flash，主控只负责发指令。
 * 好处：改动作不用重烧主控，改代码不用重编动作组。
 *
 * name 是 OLED 上显示的名字，最多 7 字符（OLED 是 ASCII 字库，不支持中文）
 * cmd  是完整指令，不含结尾的感叹号（is2_send 会自动补）：
 *         $DGS:0            执行第 0 组（单帧动作）
 *         $DGT:1-3,1        执行第 1~3 组一遍（多帧动作，1 = 遍数，0 = 一直循环）
 *       组号怎么分：一个 N 帧的动作占连续 N 个组，由上位机自动算好。
 * ⚠ 别用 0（无限循环）：按键只有「换动作」和「执行一次」，按下去就停不下来了，
 *   真要用循环就用上位机串口发 $DST! 停。
 */
typedef struct {
    const char *name;
    const char *cmd;
} action_t;

/* ★★ 这张表由上位机「动作编辑器 → 生成 C8T6 动作表」直接生成 ★★
 * 下面的组号是按示例工程 8 个动作排的。你重新标定/增删动作后，
 * 一定要用上位机重新生成一次，否则组号会和板子上对不上。 */
static const action_t s_actions[] = {
    { "STOP",  "$DGS:0"      },   /* 全停      G0000 */
    { "SCANR", "$DGT:1-2,1"  },   /* 向右扫    G0001~G0002 */
    { "SCANL", "$DGT:3-4,1"  },   /* 向左扫    G0003~G0004 */
    { "WAVE",  "$DGT:5-7,1"  },   /* 左右摆    G0005~G0007 */
    { "UP",    "$DGS:8"      },   /* 抬头      G0008 */
    { "DOWN",  "$DGS:9"      },   /* 低头      G0009 */
    { "NOD",   "$DGT:10-12,1"},   /* 点头      G0010~G0012 */
    { "CIRC",  "$DGT:13-15,1"},   /* 环绕      G0013~G0015 */
};

#define ACT_NUM   8

/* 1 = 每个动作只许执行一次，执行后须按 PB11 换动作才解锁
   0 = 允许同一个动作连续执行（只保留"执行中不响应"的防连按） */
#define LOCK_AFTER_RUN   1

/* 编译期校验：动作表元素数必须等于 ACT_NUM */
typedef char act_num_check[(sizeof(s_actions) / sizeof(s_actions[0]) == ACT_NUM) ? 1 : -1];

static uint8_t g_done = 0;   /* 1 = 当前动作已执行过，PB1 已锁 */
static char    g_last_tx[18] = "$DGS:?";

/* 把这次要发的指令记下来，OLED 第 3 行直接显示，方便确认到底发了什么。
 * 注意别超过 12 字符，否则 "TX:" + 指令会超出 OLED 的 16 列被截断。 */
static void fmt_cmd(const char *cmd)
{
    uint8_t i = 0;
    while (cmd[i] && i < sizeof(g_last_tx) - 2) {
        g_last_tx[i] = cmd[i];
        i++;
    }
    g_last_tx[i] = 0;
}

static void run_action(uint8_t idx)
{
    if (idx >= ACT_NUM) idx = 0;
    is2_send(s_actions[idx].cmd);           /* 例如 $DGT:1-3,1! */
    fmt_cmd(s_actions[idx].cmd);
    g_run_cnt++;
    g_done = 1;
}

/* ---------------- OLED 刷新 ---------------- */
static void Draw(uint8_t idx)
{
    /* 第 1 行：标题 + 命令来源 + 序号/总数 */
    OLED_ShowString(1, 1, "GBL:");
    OLED_ShowString(1, 5, g_src_serial ? "SER" : "KEY");
    OLED_ShowNum(1, 9, idx + 1, 1);
    OLED_ShowString(1, 10, "/");
    OLED_ShowNum(1, 11, ACT_NUM, 1);

    /* 第 2 行：当前选中的动作（就是动作组编号） */
    OLED_ShowString(2, 1, ">");
    OLED_ShowString(2, 2, (char *)s_actions[idx].name);

    /* 第 3 行：上一次真正发给舵机板的指令，调试时照这个核对 */
    OLED_ShowString(3, 1, "TX:");
    OLED_ShowString(3, 4, g_last_tx);

    /* 第 4 行：执行次数 + 按键锁状态 */
    OLED_ShowString(4, 1, "RUN");
    OLED_ShowNum(4, 4, g_run_cnt, 3);
    OLED_ShowString(4, 9, g_done ? "DONE " : "READY");
}

/* ---------------- 上位机命令解析 ---------------- */
static void report_status(void)
{
    Serial_Printf("ST T=%d V=%d RUN=%d SRC=%s\r\n",
                  (int)g_tilt_deg, (int)g_pan_speed, (int)g_run_cnt,
                  g_src_serial ? "SER" : "KEY");
}

static void handle_line(char *s)
{
    int a = 0, b = 0;

    switch (s[0]) {
    case 'G': case 'g':
        /* 上位机发 "G3" = 执行动作表里第 3 个动作 */
        if (sscanf(s + 1, "%d", &a) == 1 && a >= 0 && a < ACT_NUM) {
            run_action((uint8_t)a);
        } else { Serial_Printf("ERR G\r\n"); return; }
        break;

    case 'T': case 't':
        if (sscanf(s + 1, "%d", &a) == 1 && a >= 0 && a <= 180) {
            gimbal_tilt_deg((uint8_t)a);
            g_tilt_deg = (uint8_t)a;
            g_run_cnt++;
        } else { Serial_Printf("ERR T\r\n"); return; }
        break;

    case 'L': case 'l':
        if (sscanf(s + 1, "%d", &a) == 1 && a >= -360 && a <= 360) {
            gimbal_pan_turn((int16_t)a, 60);
            g_run_cnt++;
        } else { Serial_Printf("ERR L\r\n"); return; }
        break;

    case 'V': case 'v':
        if (sscanf(s + 1, "%d", &a) == 1 && a >= -100 && a <= 100) {
            gimbal_pan_speed((int16_t)a);
            g_pan_speed = (int16_t)a;
        } else { Serial_Printf("ERR V\r\n"); return; }
        break;

    case 'P': case 'p':
        if (sscanf(s + 1, "%d %d", &a, &b) == 2
            && a >= 0 && a <= 23 && b >= 500 && b <= 2500) {
            is2_servo((uint8_t)a, (uint16_t)b, 0);
        } else { Serial_Printf("ERR P\r\n"); return; }
        break;

    case 'C': case 'c':
        gimbal_center();
        g_tilt_deg = 90;
        g_pan_speed = 0;
        g_run_cnt++;
        break;

    case 'S': case 's':
        gimbal_estop();
        g_pan_speed = 0;
        break;

    case '?':
        report_status();
        return;

    default:
        Serial_Printf("ERR unknown\r\n");
        return;
    }

    Serial_Printf("OK\r\n");
}

/* ---------------- main ---------------- */
int main(void)
{
    char    line[40];
    uint8_t idx   = 0;
    uint8_t dirty = 1;

    OLED_Init();
    Key_Init();
    Serial_Init();
    gimbal_init(115200);        /* 与 ZL-IS2 用户串口一致 */

    gimbal_center();
    OLED_Clear();
    Serial_Printf("GIMBAL READY\r\n");

    while (1) {
        KeyEvent k = Key_Scan();

        if (k == KEY2_SHORT) {                 /* PB11：换下一个动作 */
            idx = (uint8_t)((idx + 1) % ACT_NUM);
            g_done = 0;                        /* 换动作即解锁 */
            g_src_serial = 0;
            dirty = 1;
        } else if (k == KEY1_SHORT) {          /* PB1：执行当前动作一次 */
            if (!LOCK_AFTER_RUN || !g_done) {
                g_src_serial = 0;
                run_action(idx);
                dirty = 1;
            }
        } else if (k == KEY1_LONG || k == KEY2_LONG) {
            g_src_serial = 0;
            g_done = 0;                        /* 急停后解锁 */
            gimbal_estop();
            g_pan_speed = 0;
            dirty = 1;
        }

        if (Serial_ReadLine(line, (uint8_t)sizeof(line))) {
            g_src_serial = 1;
            handle_line(line);
            dirty = 1;
        }

        if (dirty) {
            Draw(idx);
            dirty = 0;
        }

        Delay_ms(10);
    }
}
