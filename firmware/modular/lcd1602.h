/*==============================================================================
 * 文件名称：lcd1602.h
 * 模块功能：LCD1602 液晶显示底层驱动与数值格式化输出接口声明（4 位总线）
 *============================================================================*/
#ifndef __LCD1602_H__
#define __LCD1602_H__

#include "config.h"

void lcd_write(uchar dat, bit is_data);

#define lcd_cmd(c)  lcd_write((c), 0)
#define lcd_data(d) lcd_write((d), 1)

void lcd_init(void);
void lcd_pos(uchar row, uchar col);
void lcd_str(char code *s);
void lcd_num2(uchar n);
void lcd_num3_zero(uint n);
void lcd_temp5(int t10);

#endif /* __LCD1602_H__ */
