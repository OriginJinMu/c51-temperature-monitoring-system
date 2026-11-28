/*==============================================================================
 * 文件名称：lcd1602.c
 * 模块功能：LCD1602 液晶显示驱动模块（4 位总线抗干扰版，RW 直接接地）
 * 硬件连接：RS = P2.6，E = P2.7，RW = GND，D4~D7 = P3.2~P3.5（D0~D3 悬空），
 *           VEE（对比度）经 1.5kΩ 固定电阻接地
 * 说    明：4 位模式下 1 个字节拆成“高 4 位 + 低 4 位”分两次送出；
 *           写操作期间短暂关闭中断，防止 Timer0 中断破坏时序。
 *============================================================================*/
#include "lcd1602.h"
#include "delay.h"

/* 把 4 位数据放到 D4~D7 上，并产生一个 E 使能脉冲（LCD 在 E 下降沿读走数据） */
static void lcd_send_nibble(uchar nib)
{
    LCD_D4 = (nib & 0x01) ? 1 : 0;
    LCD_D5 = (nib & 0x02) ? 1 : 0;
    LCD_D6 = (nib & 0x04) ? 1 : 0;
    LCD_D7 = (nib & 0x08) ? 1 : 0;
    _nop_();
    _nop_();
    _nop_();                    /* 建立时间，等待数据线电平稳定 */
    LCD_E = 1;
    delay_us(5);                /* 使能脉冲宽度，兼容面包板分布电容 */
    LCD_E = 0;
    _nop_();
    _nop_();
}

void lcd_write(uchar dat, bit is_data)
{
    bit ea_save = EA;
    EA = 0;                     /* 短暂关中断，防止 100us Timer0 破坏时序与 P2 口冲突 */
    LCD_E  = 0;
    LCD_RS = is_data;
    lcd_send_nibble(dat >> 4);  /* 先发送高 4 位 */
    lcd_send_nibble(dat & 0x0F);/* 再发送低 4 位 */
    EA = ea_save;

    if (!is_data && (dat == 0x01 || dat == 0x02))
        delay_ms(3);            /* 清屏/归位指令给足 3ms */
    else
        delay_us(80);           /* 普通指令/数据延时 80us */
}

void lcd_init(void)
{
    LCD_E  = 0;
    LCD_RS = 0;
    delay_ms(80);               /* 上电稳压延时 80ms，适配实物 LCD1602 */

    /* HD44780 4 位模式标准唤醒与切换序列 */
    lcd_send_nibble(0x03); delay_ms(5);
    lcd_send_nibble(0x03); delay_ms(2);
    lcd_send_nibble(0x03); delay_ms(2);
    lcd_send_nibble(0x02); delay_ms(2);

    lcd_cmd(0x28); delay_ms(2); /* 4 位数据总线、2 行显示、5x8 点阵 */
    lcd_cmd(0x0C); delay_ms(2); /* 开显示、关光标、不闪烁 */
    lcd_cmd(0x06); delay_ms(2); /* 写字符后地址指针自动加 1 */
    lcd_cmd(0x01); delay_ms(5); /* 清屏 */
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
