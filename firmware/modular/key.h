/*==============================================================================
 * 文件名称：key.h
 * 模块功能：独立按键非阻塞扫描（短按/长按/连发）与参数调节接口声明
 *============================================================================*/
#ifndef __KEY_H__
#define __KEY_H__

#include "config.h"

void  reset_stats(void);
bit   adj_high(char dir);
bit   adj_low(char dir);
bit   adj_pwm(char dir);
void  adjust_value(char dir);
uchar read_raw_key(void);
void  scan_keys_10ms(void);

#endif /* __KEY_H__ */
