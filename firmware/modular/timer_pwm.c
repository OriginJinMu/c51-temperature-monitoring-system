/*==============================================================================
 * 文件名称：timer_pwm.c
 * 模块功能：Timer0 硬件初始化与 100us 中断服务程序
 * 说    明：1) 产生 100Hz、100 级分辨率 PWM 驱动 L298N 直流风扇
 *           2) 维护 10ms 系统节拍与分级蜂鸣器鸣叫节奏
 * 硬件连接：FAN_PWM = P2.5 -> L298N ENA(Pin 6)，FAN_IN1 = P2.1，FAN_IN2 = P2.2，
 *           BUZZER = P1.0（经 PNP 三极管驱动，低电平发声）
 *============================================================================*/
#include "timer_pwm.h"

/* 定时器 0 内部时基变量（只在本文件内使用） */
static volatile uchar pwm_cnt;     /* PWM 周期计数器：0~99（10ms 周期 = 100Hz） */
static volatile uchar tick_100us;  /* 100us 计数到 10 产生 1ms */
static volatile uchar tick_1ms;    /* 1ms 计数到 10 产生 10ms */
static volatile uchar beep_10ms;   /* 蜂鸣器节奏计时器（0~999ms） */

volatile bit flag_10ms;            /* 10ms 调度标志 */

/*------------------------------------------------------------------------------
 * 函数名：hw_timer0_init
 * 功  能：配置 Timer0 为 100us 自动重载中断（软件 PWM + 10ms 系统时基）
 * 晶  振：11.0592MHz（1 机器周期 = 1.085us）
 *         Timer0：256 - 92 = 164 (0xA4) -> 99.83us ≈ 100us
 *----------------------------------------------------------------------------*/
void hw_timer0_init(void)
{
    TMOD = 0x02;        /* Timer0 模式 2（8位自动重载） */
    TH0  = 0xA4;
    TL0  = 0xA4;
    ET0  = 1;           /* 允许 Timer0 中断 */
    TR0  = 1;           /* 启动 Timer0 */
    EA   = 1;           /* 开启总中断 */
}

/*------------------------------------------------------------------------------
 * 中断号 1：Timer0 100us 中断
 * 功  能：1) 产生 100Hz、100 级分辨率 PWM 驱动 L298N 直流风扇
 *         2) 维护 10ms 系统节拍与分级蜂鸣器鸣叫节奏
 *----------------------------------------------------------------------------*/
void timer0_isr(void) interrupt 1
{
    /* 1. 软件 PWM 产生（周期 100 * 100us = 10ms，即 100Hz） */
    pwm_cnt++;
    if (pwm_cnt >= 100)
        pwm_cnt = 0;

    if (pwm_duty == 0)
    {
        FAN_PWM = 0;
        FAN_IN1 = 0;
        FAN_IN2 = 0;
    }
    else
    {
        FAN_IN1 = 1;
        FAN_IN2 = 0;
        FAN_PWM = (pwm_cnt < pwm_duty) ? 1 : 0;
    }

    /* 2. 1ms / 10ms 系统时基与蜂鸣器变频节拍 */
    tick_100us++;
    if (tick_100us >= 10)
    {
        tick_100us = 0;
        tick_1ms++;
        if (tick_1ms >= 10)
        {
            tick_1ms = 0;
            flag_10ms = 1;

            beep_10ms++;
            if (beep_10ms >= 100)
                beep_10ms = 0;

            /* 蜂鸣器分级节奏：静音或正常时关闭；高温急促双滴，低温缓慢单滴 */
            if (mute || alarm_state == 0)
                BUZZER = ACT_OFF;
            else if (alarm_state == 2)
                BUZZER = (beep_10ms < 12 || (beep_10ms >= 22 && beep_10ms < 34)) ? ACT_ON : ACT_OFF;
            else
                BUZZER = (beep_10ms < 18) ? ACT_ON : ACT_OFF;
        }
    }
}
