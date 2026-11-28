/*==============================================================================
 * 文件名称：control.c
 * 模块功能：智能闭环温控与三色状态指示模块实现
 * 输    入：temp10（滤波后温度）、limit_high/limit_low（上下限）、
 *           ctrl_level（控制级别）、mode_auto/manual_pwm（模式与手动占空比）
 * 输    出：pwm_duty（交给 Timer0 中断输出 PWM）、HEATER、LED_HIGH/LED_OK/LED_LOW、
 *           alarm_state（交给 Timer0 中断控制蜂鸣器节奏）
 *============================================================================*/
#include "control.h"

void update_control(void)
{
    int hi10, lo10, diff;
    int calc_pwm;
    uchar base_pwm, slope;

    if (!sensor_ok)
    {
        /* 传感器离线保护：关闭风扇与加热器，红灯常亮提示故障 */
        pwm_duty    = 0;
        fan_active  = 0;
        heat_active = 0;
        HEATER      = ACT_OFF;
        LED_HIGH    = ACT_ON;
        LED_OK      = ACT_OFF;
        LED_LOW     = ACT_OFF;
        alarm_state = 2;
        return;
    }

    hi10 = (int)limit_high * 10;
    lo10 = (int)limit_low  * 10;

    /* 1. 判定高/低温报警与三色状态 LED */
    if (temp10 > hi10)
    {
        alarm_state = 2;
        LED_HIGH = ACT_ON;
        LED_OK   = ACT_OFF;
        LED_LOW  = ACT_OFF;
    }
    else if (temp10 < lo10)
    {
        alarm_state = 1;
        LED_HIGH = ACT_OFF;
        LED_OK   = ACT_OFF;
        LED_LOW  = ACT_ON;
    }
    else
    {
        alarm_state = 0;
        LED_HIGH = ACT_OFF;
        LED_OK   = ACT_ON;
        LED_LOW  = ACT_OFF;
    }

    /* 2. 手动模式：直接输出手动设定 PWM，关闭自动加热 */
    if (!mode_auto)
    {
        pwm_duty    = manual_pwm;
        heat_active = 0;
        HEATER      = ACT_OFF;
        return;
    }

    /* 3. 自动模式 — 低温加热滞回控制 */
    if (temp10 < lo10)
        heat_active = 1;
    else if (temp10 >= lo10 + HYST_TEMP10)
        heat_active = 0;

    HEATER = heat_active ? ACT_ON : ACT_OFF;

    /* 4. 自动模式 — 分级比例调速 + 滞回防抖 */
    if (ctrl_level == 1)
    {
        /* Lv1 节能：超上限起转 30%，每超 1℃ +7% */
        base_pwm = 30;
        slope    = 7;
    }
    else if (ctrl_level == 2)
    {
        /* Lv2 标准：超上限起转 40%，每超 1℃ +10% */
        base_pwm = 40;
        slope    = 10;
    }
    else
    {
        /* Lv3 强冷：超上限起转 55%，每超 1℃ +15%，且提前 2℃ 微风预冷 */
        base_pwm = 55;
        slope    = 15;
    }

    /* 滞回启停判定 */
    if (temp10 >= hi10)
        fan_active = 1;
    else if (temp10 <= hi10 - HYST_TEMP10)
        fan_active = 0;

    if (fan_active)
    {
        diff = temp10 - hi10;
        if (diff < 0) diff = 0;
        calc_pwm = (int)base_pwm + (diff * (int)slope) / 10;
        if (calc_pwm > 100) calc_pwm = 100;
        pwm_duty = (uchar)calc_pwm;
    }
    else if (ctrl_level == 3 && temp10 >= hi10 - 20 && !heat_active)
    {
        /* 强冷模式下，距上限 2℃ 以内开启 25% 预冷微风 */
        pwm_duty = 25;
    }
    else
    {
        pwm_duty = 0;
    }
}
