/*==============================================================================
 * 项目名称：基于 51 单片机的智能闭环温度监测与 PWM 调速控制系统（4位LCD精简稳固版）
 * 文件名称：config.h
 * 模块功能：系统公共配置、硬件引脚定义、常量宏与全局状态变量声明
 * 适用芯片：AT89C51 / STC89C52（晶振频率：11.0592MHz，Keil C51 兼容）
 *
 * 对应“代码（完整）\object.c”（4 位 LCD、无串口、FAN_PWM = P2.5 的最新版本）。
 * 每个模块编译的第一步都是 #include 自己的头文件，再由它包含 config.h，
 * 所以所有 .c 文件看到的引脚名、常量、变量名都完全一致。
 *============================================================================*/
#ifndef __CONFIG_H__
#define __CONFIG_H__

#include <reg51.h>
#include <intrins.h>

typedef unsigned char uchar;
typedef unsigned int  uint;

/*-------------------- 硬件引脚定义 --------------------*/
sbit DQ       = P3^7;   /* DS18B20 单总线数据引脚 */

/* LCD1602 4 位模式接口（RW 实物直接接 GND，D0~D3 悬空） */
sbit LCD_RS   = P2^6;   /* LCD1602 寄存器选择：0=指令，1=数据 */
sbit LCD_E    = P2^7;   /* LCD1602 使能信号 */
sbit LCD_D4   = P3^2;   /* LCD1602 数据位 D4 */
sbit LCD_D5   = P3^3;   /* LCD1602 数据位 D5 */
sbit LCD_D6   = P3^4;   /* LCD1602 数据位 D6 */
sbit LCD_D7   = P3^5;   /* LCD1602 数据位 D7 */

sbit BUZZER   = P1^0;   /* 有源蜂鸣器（低电平发声） */

sbit LED_HIGH = P1^4;   /* D1 高温报警红灯（低电平点亮） */
sbit LED_OK   = P1^5;   /* D2 温度正常绿灯（低电平点亮） */
sbit LED_LOW  = P1^6;   /* D3 低温报警蓝灯（低电平点亮） */

sbit FAN_PWM  = P2^5;   /* L298N ENA（Pin 6）：PWM 调速输出（按最新原理图接 P2.5） */
sbit FAN_IN1  = P2^1;   /* L298N IN1（Pin 5）：风扇正转控制 */
sbit FAN_IN2  = P2^2;   /* L298N IN2（Pin 7）：风扇方向控制（常态为 0） */
sbit HEATER   = P2^3;   /* D4 低温加热黄灯/执行器输出（低电平开启） */

/*-------------------- 按键定义（低电平按下） --------------------*/
sbit KEY1_PIN = P1^1;   /* 按键 1：静音/切换设置项（长按切页） */
sbit KEY2_PIN = P1^2;   /* 按键 2：加 / 上调 */
sbit KEY3_PIN = P1^3;   /* 按键 3：减 / 下调 */
sbit KEY4_PIN = P1^7;   /* 按键 4：短按切页，长按切自动/手动 */

#define KEY_NONE       0
#define KEY_K1         1
#define KEY_K2         2
#define KEY_K3         3
#define KEY_K4         4
#define LONG_PRESS_TKS 80   /* 长按判定阈值：80 * 10ms = 800ms */

/*-------------------- 输出电平与控制常量 --------------------*/
#define ACT_ON         0
#define ACT_OFF        1

#define LIMIT_MIN_VAL  0    /* 设定温度最小值（℃） */
#define LIMIT_MAX_VAL  125  /* 设定温度最大值（℃） */
#define HIGH_DEFAULT   30   /* 默认上限温度（℃） */
#define LOW_DEFAULT    20   /* 默认下限温度（℃） */
#define HYST_TEMP10    5    /* 滞回防抖带宽：0.5℃（放大 10 倍） */

/*-------------------- LCD1602 与 DS18B20 常量 --------------------*/
#define DEGREE         0xDF /* LCD1602 '°' 字符编码 */
#define LCD_ROW0_ADDR  0x80
#define LCD_ROW1_ADDR  0xC0

#define DS_CMD_SKIP_ROM     0xCC
#define DS_CMD_CONVERT_T    0x44
#define DS_CMD_READ_SCRATCH 0xBE

/*-------------------- 滤波窗口常量 --------------------*/
#define FILTER_SIZE    5    /* 5 点中位值平均滤波窗口 */

/*-------------------- 共享系统状态变量（定义于 main.c） --------------------*/
extern int   temp10;        /* 滤波后当前温度（放大 10 倍，如 250=25.0℃） */
extern int   prev_temp10;   /* 上一周期温度，用于计算变化趋势 */
extern int   temp_max10;    /* 运行期间历史最高温度（0.1℃） */
extern int   temp_min10;    /* 运行期间历史最低温度（0.1℃） */
extern char  temp_trend;    /* 温度趋势：1=升温('^')，-1=降温('v')，0=平稳('-') */

extern uchar limit_high;    /* 报警与降温上限（℃） */
extern uchar limit_low;     /* 低温加热下限（℃） */
extern uchar ctrl_level;    /* 控制级别：1=节能，2=标准，3=强冷 */
extern uchar manual_pwm;    /* 手动模式风扇占空比（0/25/50/75/100） */
extern volatile uchar pwm_duty;    /* 当前实时输出 PWM 占空比（0~100） */

extern uchar ui_page;       /* 当前显示页：0=主监控，1=参数设置，2=极值诊断 */
extern uchar set_item;      /* 设置页焦点：0=Hi, 1=Lo, 2=Lv, 3=Mode/PWM */
extern uint  crc_err_cnt;   /* DS18B20 CRC 累计校验失败次数 */

extern bit   mode_auto;     /* 1=自动闭环调速(AUTO)，0=手动调速(MANU) */
extern bit   mute;          /* 1=蜂鸣器静音，0=正常报警 */
extern bit   sensor_ok;     /* 1=传感器在线且校验通过，0=离线/故障 */
extern bit   crc_ok;        /* 最近一次读取 CRC-8 是否通过 */
extern bit   stats_valid;   /* 历史极值是否已初始化 */
extern bit   fan_active;    /* 滞回状态：自动降温风扇是否已激活 */
extern bit   heat_active;   /* 滞回状态：低温加热是否已激活 */

/* 报警状态：0=正常，1=低温报警，2=高温报警 */
extern volatile uchar alarm_state;

#endif /* __CONFIG_H__ */
