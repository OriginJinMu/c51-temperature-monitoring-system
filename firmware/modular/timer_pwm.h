/*==============================================================================
 * 文件名称：timer_pwm.h
 * 模块功能：Timer0 100us 自动重载中断接口声明（软件 PWM + 10ms 时基 + 蜂鸣器节奏）
 *============================================================================*/
#ifndef __TIMER_PWM_H__
#define __TIMER_PWM_H__

#include "config.h"

extern volatile bit flag_10ms;  /* 10ms 主循环调度标志 */

void hw_timer0_init(void);

#endif /* __TIMER_PWM_H__ */
