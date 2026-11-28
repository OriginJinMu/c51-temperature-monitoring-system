/*==============================================================================
 * 文件名称：ui.c
 * 模块功能：多页面 LCD1602 界面刷新实现（严格 16 列防闪烁排版）
 *           Page 0：主监控页 | Page 1：参数设置页 | Page 2：极值与 CRC 诊断页
 * 说    明：每行固定写满 16 个字符（不够的补空格），
 *           这样新旧内容互相覆盖，不会残留上一次的旧字符，也不用清屏。
 *============================================================================*/
#include "ui.h"
#include "lcd1602.h"

void refresh_lcd(void)
{
    uchar duty_snap;
    char t_ch;

    duty_snap = pwm_duty;

    if (ui_page == 0)
    {
        /* Page 0 第 1 行：T: 27.5°C^ F:60%  (共 16 字符) */
        lcd_pos(0, 0);
        if (!sensor_ok)
        {
            lcd_str("No sensor/CRC!  ");
        }
        else
        {
            lcd_str("T:");
            lcd_temp5(temp10);
            lcd_data(DEGREE);
            lcd_data('C');
            t_ch = (temp_trend > 0) ? '^' : ((temp_trend < 0) ? 'v' : '-');
            lcd_data((uchar)t_ch);
            lcd_data(' ');
            lcd_data('F');
            if (duty_snap >= 100)
            {
                lcd_str("100%");
            }
            else
            {
                lcd_data(':');
                lcd_num2(duty_snap);
                lcd_data('%');
            }
        }

        /* Page 0 第 2 行：AL2 H:30 L:20 OK  (共 16 字符) */
        lcd_pos(1, 0);
        if (mode_auto)
        {
            lcd_data('A');
            lcd_data('L');
            lcd_data((uchar)('0' + ctrl_level));
            lcd_data(' ');
        }
        else
        {
            lcd_str("MAN ");
        }

        lcd_data('H');
        if (limit_high < 100) lcd_data(':');
        lcd_num2(limit_high);
        lcd_data(' ');

        lcd_data('L');
        if (limit_low < 100) lcd_data(':');
        lcd_num2(limit_low);
        lcd_data(' ');

        if (mute)
            lcd_str("MU");
        else if (alarm_state == 2)
            lcd_str("HI");
        else if (alarm_state == 1)
            lcd_str("LO");
        else
            lcd_str("OK");
    }
    else if (ui_page == 1)
    {
        /* Page 1 参数设置页：第 1 行 ">H:30 °C L:20 °C" (精确 16 字符) */
        lcd_pos(0, 0);
        lcd_data((set_item == 0) ? '>' : ' ');
        lcd_str("H:");
        lcd_num2(limit_high);
        if (limit_high < 100) lcd_data(' ');
        lcd_data(DEGREE);
        lcd_data('C');

        lcd_data((set_item == 1) ? '>' : ' ');
        lcd_str("L:");
        lcd_num2(limit_low);
        if (limit_low < 100) lcd_data(' ');
        lcd_data(DEGREE);
        lcd_data('C');

        /* Page 1 第 2 行：" Lv:2  >Md:AUTO " 或 " Lv:2  >PW:50%  " (精确 16 字符) */
        lcd_pos(1, 0);
        lcd_data((set_item == 2) ? '>' : ' ');
        lcd_str("Lv:");
        lcd_data((uchar)('0' + ctrl_level));
        lcd_str("  ");

        lcd_data((set_item == 3) ? '>' : ' ');
        if (mode_auto)
        {
            lcd_str("Md:AUTO ");
        }
        else
        {
            lcd_str("PW:");
            if (manual_pwm >= 100)
                lcd_str("100% ");
            else
            {
                lcd_num2(manual_pwm);
                lcd_str("%  ");
            }
        }
    }
    else
    {
        /* Page 2 极值统计与 CRC 诊断页 (精确 16 字符) */
        lcd_pos(0, 0);
        lcd_str("Hi:");
        if (stats_valid) lcd_temp5(temp_max10);
        else             lcd_str(" --.-");
        lcd_str("Lo:");
        if (stats_valid) lcd_temp5(temp_min10);
        else             lcd_str(" --.-");

        lcd_pos(1, 0);
        lcd_str(crc_ok ? "CRC:OK  " : "CRC:ERR ");
        lcd_str("ERR:");
        lcd_num3_zero(crc_err_cnt);
        lcd_data(' ');
    }
}
