#ifndef __LCD1602_H
#define __LCD1602_H

#include <reg51.h>

// 引脚定义，根据你的硬件修改
sbit LCD_RS = P2^0;
sbit LCD_RW = P2^1;
sbit LCD_E  = P2^2;
#define LCD_DATA_PORT P0

void Lcd1602_DelayMs(unsigned int ms);                // ms软件延时
void Lcd1602_WriteCmd(unsigned char cmd);             // 写命令
void Lcd1602_WriteData(unsigned char dat);            // 写显示数据
void Lcd1602_Init(void);                              // 1602初始化
void Lcd1602_SetPos(unsigned char row, unsigned char col); // 设置光标位置
void Lcd1602_ShowStr(unsigned char row, unsigned char col, unsigned char *str); // 显示字符串
void Lcd1602_ShowNum(unsigned char row, unsigned char col, unsigned int num, unsigned char len); // 显示数字，高位补0

// 扩展功能函数
void Lcd1602_Clear(void);                             // 清屏
void Lcd1602_CursorOn(void);                          // 开启下划线光标（不闪烁）
void Lcd1602_CursorOff(void);                         // 关闭光标
void Lcd1602_CursorBlink(void);                       // 光标闪烁
void Lcd1602_ScrollLeft(void);                        // 整屏字符左移一格
void Lcd1602_ScrollRight(void);                       // 整屏字符右移一格
void Lcd1602_CursorLeft(void);                        // 光标左移一格，文字不动
void Lcd1602_CursorRight(void);                       // 光标右移一格，文字不动

#endif