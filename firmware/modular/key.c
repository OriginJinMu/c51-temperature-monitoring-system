/*==============================================================================
 * 文件名称：key.c
 * 模块功能：按键动作分发与非阻塞短按/长按/连发扫描（每 10ms 调用一次）
 * 硬件连接：KEY1 = P1.1，KEY2 = P1.2，KEY3 = P1.3，KEY4 = P1.7，
 *           按键一端接单片机引脚、另一端接 GND，按下为低电平
 *============================================================================*/
#include "key.h"
#include "control.h"
#include "ui.h"

void reset_stats(void)
{
    if (sensor_ok)
    {
        temp_max10  = temp10;
        temp_min10  = temp10;
        stats_valid = 1;
    }
    else
    {
        stats_valid = 0;
    }
    crc_err_cnt = 0;
}

bit adj_high(char dir)
{
    if (dir > 0 && limit_high < LIMIT_MAX_VAL)          { limit_high++; return 1; }
    if (dir < 0 && limit_high > (uchar)(limit_low + 1)) { limit_high--; return 1; }
    return 0;
}

bit adj_low(char dir)
{
    if (dir > 0 && (uchar)(limit_low + 1) < limit_high) { limit_low++;  return 1; }
    if (dir < 0 && limit_low > LIMIT_MIN_VAL)           { limit_low--;  return 1; }
    return 0;
}

bit adj_pwm(char dir)
{
    if (dir > 0 && manual_pwm < 100) { manual_pwm = (uchar)(manual_pwm + 25); return 1; }
    if (dir < 0 && manual_pwm >= 25) { manual_pwm = (uchar)(manual_pwm - 25); return 1; }
    return 0;
}

void adjust_value(char dir)
{
    if (ui_page == 0)
    {
        /* 主页直接快捷调整：自动模式调上限，手动模式调 PWM */
        if (mode_auto) adj_high(dir);
        else           adj_pwm(dir);
    }
    else if (ui_page == 1)
    {
        if (set_item == 0)      adj_high(dir);
        else if (set_item == 1) adj_low(dir);
        else if (set_item == 2)
        {
            if (dir > 0 && ctrl_level < 3) ctrl_level++;
            else if (dir < 0 && ctrl_level > 1) ctrl_level--;
        }
        else
        {
            /* 设置项 3：在 AUTO 与 MANU(0/25/50/75/100%) 之间循环切换 */
            if (mode_auto)
            {
                mode_auto  = 0;
                manual_pwm = (dir > 0) ? 25 : 100;
            }
            else if (dir > 0)
            {
                if (manual_pwm < 100) manual_pwm = (uchar)(manual_pwm + 25);
                else                  mode_auto  = 1;
            }
            else
            {
                if (manual_pwm >= 25) manual_pwm = (uchar)(manual_pwm - 25);
                else                  mode_auto  = 1;
            }
        }
    }
    else
    {
        /* 诊断页按加/减可清零极值与错误统计 */
        reset_stats();
    }
}

uchar read_raw_key(void)
{
    if (!KEY1_PIN) return KEY_K1;
    if (!KEY2_PIN) return KEY_K2;
    if (!KEY3_PIN) return KEY_K3;
    if (!KEY4_PIN) return KEY_K4;
    return KEY_NONE;
}

void scan_keys_10ms(void)
{
    static uchar last_key;
    static uchar hold_ticks;
    static bit   long_fired;
    uchar cur_key = read_raw_key();
    bit   changed = 0;

    if (cur_key != KEY_NONE)
    {
        if (cur_key == last_key)
        {
            if (hold_ticks < 250)
                hold_ticks++;

            /* 长按触发（800ms） */
            if (hold_ticks == LONG_PRESS_TKS && !long_fired)
            {
                long_fired = 1;
                if (cur_key == KEY_K1)
                {
                    /* 长按 K1：切换显示页面 */
                    ui_page = (uchar)((ui_page + 1) % 3);
                    changed = 1;
                }
                else if (cur_key == KEY_K4)
                {
                    /* 长按 K4：快捷切换 AUTO / MANU 模式 */
                    mode_auto = !mode_auto;
                    changed   = 1;
                }
            }
            /* K2/K3 长按支持连续快调（每 150ms 自动递增/递减一次） */
            else if (hold_ticks > LONG_PRESS_TKS &&
                     ((hold_ticks - LONG_PRESS_TKS) % 15 == 0))
            {
                if (cur_key == KEY_K2) { adjust_value(1);  changed = 1; }
                if (cur_key == KEY_K3) { adjust_value(-1); changed = 1; }
            }
        }
        else
        {
            last_key   = cur_key;
            hold_ticks = 1;
            long_fired = 0;
        }
    }
    else
    {
        /* 按键松开：若按下时间 >= 20ms 且未触发长按，则执行短按动作 */
        if (last_key != KEY_NONE && hold_ticks >= 2 && !long_fired)
        {
            if (last_key == KEY_K1)
            {
                if (ui_page == 0)      mute = !mute;
                else if (ui_page == 1) set_item = (uchar)((set_item + 1) & 0x03);
                else                   reset_stats();
                changed = 1;
            }
            else if (last_key == KEY_K2)
            {
                adjust_value(1);
                changed = 1;
            }
            else if (last_key == KEY_K3)
            {
                adjust_value(-1);
                changed = 1;
            }
            else if (last_key == KEY_K4)
            {
                ui_page = (uchar)((ui_page + 1) % 3);
                changed = 1;
            }
        }
        last_key   = KEY_NONE;
        hold_ticks = 0;
        long_fired = 0;
    }

    if (changed)
    {
        update_control();
        refresh_lcd();
    }
}
