/*==============================================================================
 * 项目名称：基于 51 单片机的智能闭环温度监测与 PWM 调速控制系统（模块化版本）
 * 文件名称：main.c
 * 模块功能：全局状态变量定义、硬件上电初始化与 10ms 非阻塞时间片主调度循环
 * 适用芯片：AT89C51 / STC89C52（晶振频率：11.0592MHz，Keil C51 兼容）
 *
 * Keil C51 编译说明：
 *   将本目录下全部 8 个 .c 文件加入同一个 Keil C51 工程的 Source Group，
 *   确保所有 .h 头文件位于同一目录（或在 Include Paths 中添加该目录），
 *   晶振设为 11.0592MHz，勾选 Output -> Create HEX File 即可直接编译生成 HEX。
 *============================================================================*/
#include "config.h"
#include "delay.h"
#include "timer_pwm.h"
#include "lcd1602.h"
#include "ds18b20.h"
#include "control.h"
#include "ui.h"
#include "key.h"

/*-------------------- 全局系统状态变量定义 --------------------*/
int   temp10;               /* 滤波后当前温度（放大 10 倍，如 250=25.0℃） */
int   prev_temp10;          /* 上一周期温度，用于计算变化趋势 */
int   temp_max10;           /* 运行期间历史最高温度（0.1℃） */
int   temp_min10;           /* 运行期间历史最低温度（0.1℃） */
char  temp_trend;           /* 温度趋势：1=升温('^')，-1=降温('v')，0=平稳('-') */

uchar limit_high;           /* 报警与降温上限（℃） */
uchar limit_low;            /* 低温加热下限（℃） */
uchar ctrl_level;           /* 控制级别：1=节能，2=标准，3=强冷 */
uchar manual_pwm;           /* 手动模式风扇占空比（0/25/50/75/100） */
volatile uchar pwm_duty;    /* 当前实时输出 PWM 占空比（0~100） */

uchar ui_page;              /* 当前显示页：0=主监控，1=参数设置，2=极值诊断 */
uchar set_item;             /* 设置页焦点：0=Hi, 1=Lo, 2=Lv, 3=Mode/PWM */
uint  crc_err_cnt;          /* DS18B20 CRC 累计校验失败次数 */

bit   mode_auto;            /* 1=自动闭环调速(AUTO)，0=手动调速(MANU) */
bit   mute;                 /* 1=蜂鸣器静音，0=正常报警 */
bit   sensor_ok;            /* 1=传感器在线且校验通过，0=离线/故障 */
bit   crc_ok;               /* 最近一次读取 CRC-8 是否通过 */
bit   stats_valid;          /* 历史极值是否已初始化 */
bit   fan_active;           /* 滞回状态：自动降温风扇是否已激活 */
bit   heat_active;          /* 滞回状态：低温加热是否已激活 */

/* 报警状态：0=正常，1=低温报警，2=高温报警 */
volatile uchar alarm_state;

void main(void)
{
    uchar conv_ticks   = 0;
    bit   conv_started = 0;
    int   raw_temp;

    /* 0. 初始化默认非零参数（其余全局变量已由 STARTUP.A51 清零） */
    temp10      = 250;
    prev_temp10 = 250;
    temp_max10  = -550;
    temp_min10  = 1250;
    limit_high  = HIGH_DEFAULT;
    limit_low   = LOW_DEFAULT;
    ctrl_level  = 2;
    manual_pwm  = 50;
    mode_auto   = 1;

    /* 1. I/O 上电安全初始化 */
    P1       = 0xFF;        /* 按键口置高、蜂鸣器与三色 LED 均关闭 */
    FAN_PWM  = 0;
    FAN_IN1  = 0;
    FAN_IN2  = 0;
    HEATER   = ACT_OFF;

    /* 2. 初始化 LCD1602 并显示启动画面 */
    lcd_init();
    lcd_pos(0, 0);
    lcd_str("Smart Temp Ctrl ");
    lcd_pos(1, 0);
    lcd_str("PWM+CRC Ctrl v2 ");
    /* 启动画面期间完成首次 DS18B20 温度转换，避免上电前 800ms 误报警 */
    conv_started = ds_start();
    if (conv_started)
    {
        delay_ms(780);
        if (ds_read_raw_crc(&raw_temp))
            apply_temp_raw(raw_temp);
        conv_started = ds_start();
    }
    else
    {
        delay_ms(400);
    }

    /* 3. 启动 Timer0 (100Hz PWM + 10ms 时基) */
    hw_timer0_init();

    if (!conv_started)
    {
        sensor_ok = 0;
        crc_ok    = 0;
    }
    update_control();
    refresh_lcd();

    /* 4. 主循环：10ms 非阻塞时间片调度 */
    while (1)
    {
        if (!flag_10ms)
            continue;
        flag_10ms = 0;

        /* 每 10ms 扫描一次按键（支持短按、长按与连发） */
        scan_keys_10ms();

        /* 每 80 * 10ms = 800ms 完成一次 DS18B20 转换读取与滤波控制 */
        conv_ticks++;
        if (conv_ticks >= 80)
        {
            conv_ticks = 0;

            if (conv_started && ds_read_raw_crc(&raw_temp))
            {
                apply_temp_raw(raw_temp);
            }
            else if (!conv_started)
            {
                sensor_ok = 0;
                crc_ok    = 0;
            }
            else
            {
                /* 本次 CRC 校验失败或总线断开：若连续失败则置离线 */
                if (!crc_ok && ds_reset())
                    sensor_ok = 0;
            }

            /* 立即启动下一次 12 位温度转换（耗时约 750ms） */
            conv_started = ds_start();
            if (!conv_started)
            {
                sensor_ok = 0;
                crc_ok    = 0;
            }

            update_control();
            refresh_lcd();
        }
    }
}
