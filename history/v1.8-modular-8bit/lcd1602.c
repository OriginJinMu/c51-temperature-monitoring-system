/*==============================================================================
 * 文件名称：lcd1602.c
 * 模块功能：LCD1602 液晶显示驱动模块实现
 *============================================================================*/
#include "lcd1602.h"
#include "delay.h"

/* LCD1602 初始化指令表（存入 CODE 区节省内部 RAM） */
static uchar code lcd_init_cmd[] = {0x38, 0x38, 0x38, 0x0C, 0x06, 0x01};

void lcd_write(uchar dat, bit is_data)
{
    LCD_E  = 0;
    LCD_RS = is_data;
    LCD_RW = 0;
    P0     = dat;
    LCD_E  = 1;
    delay_us(3);
    LCD_E  = 0;
    delay_ms(1);
}

void lcd_init(void)
{
    uchar i;
    LCD_E = 0;
    delay_ms(20);
    for (i = 0; i < sizeof(lcd_init_cmd); i++)
    {
        lcd_cmd(lcd_init_cmd[i]);
        delay_ms(5);
    }
}

void lcd_pos(uchar row, uchar col)
{
    lcd_cmd((uchar)((row ? LCD_ROW1_ADDR : LCD_ROW0_ADDR) + col));
}

void lcd_str(char code *s)
{
    while (*s)
        lcd_data((uchar)(*s++));
}

/* 定宽显示 2 位或 3 位整数 */
void lcd_num2(uchar n)
{
    if (n >= 100)
    {
        lcd_data((uchar)('0' + (n / 100 % 10)));
        lcd_data((uchar)('0' + (n / 10 % 10)));
        lcd_data((uchar)('0' + (n % 10)));
    }
    else
    {
        lcd_data((n >= 10) ? (uchar)('0' + (n / 10)) : ' ');
        lcd_data((uchar)('0' + (n % 10)));
    }
}

void lcd_num3_zero(uint n)
{
    uchar d = 0;
    if (n > 999) n = 999;
    while (n >= 100) { n -= 100; d++; }
    lcd_data((uchar)('0' + d));
    lcd_data((uchar)('0' + ((uchar)n / 10)));
    lcd_data((uchar)('0' + ((uchar)n % 10)));
}

/* 紧凑输出温度（固定占用 5 个字符，如 " 27.5"、"105.2"、"-12.4"） */
void lcd_temp5(int t10)
{
    uint a;
    uchar ip;
    if (t10 < 0)
    {
        a = (uint)(-t10);
        ip = (uchar)(a / 10);
        lcd_data('-');
        if (ip >= 10)
            lcd_data((uchar)('0' + (ip / 10 % 10)));
        else
            lcd_data('0');
        lcd_data((uchar)('0' + (ip % 10)));
    }
    else
    {
        a = (uint)t10;
        ip = (uchar)(a / 10);
        if (ip >= 100)
            lcd_data((uchar)('0' + (ip / 100 % 10)));
        else
            lcd_data(' ');
        if (ip >= 10)
            lcd_data((uchar)('0' + (ip / 10 % 10)));
        else
            lcd_data(' ');
        lcd_data((uchar)('0' + (ip % 10)));
    }
    lcd_data('.');
    lcd_data((uchar)('0' + (a % 10)));
}
