/*==============================================================================
 * 项目名称：基于 51 单片机的智能闭环温度监测与 PWM 调速控制系统（增强复杂度版）
 * 适用芯片：AT89C51 / STC89C52（晶振频率：11.0592MHz，Keil C51 兼容）
 *
 * 升级亮点（完全兼容原 Proteus 工程接线，新增模块均使用空闲引脚）：
 *   1. 硬件闭环控温：新增 L298N 直流风扇 PWM 无级调速（P2.0=ENA, P2.1=IN1, P2.2=IN2）
 *      与低温加热/执行器输出（P2.3=HEATER），构成高/低温双向恒温闭环。
 *   2. 定时器中断架构：Timer0 100us 自动重载中断驱动 100Hz/100级软件 PWM、
 *      系统毫秒时基与非阻塞分级声光报警；Timer1 驱动 9600bps 硬件串口。
 *   3. 智能控制算法：支持自动模式（AUTO：3档控制级别 Lv1/Lv2/Lv3 + 温差比例调速
 *      + 0.5℃ 滞回防抖）与手动调速模式（MANU：0/25/50/75/100% 占空比演示）。
 *   4. 抗干扰数据采集：DS18B20 完整 9 字节暂存器读取 + Dallas CRC-8 校验 +
 *      5 点去极值滑动平均滤波 + 温度变化趋势与历史极值（Hi/Lo）统计。
 *   5. 多页交互与串口上位机：LCD1602 三页切换（监控/参数设置/极值诊断），
 *      兼容原 3 按键（长按 P1.1 切页）及可选第 4 键（P1.7），支持串口实时上报与指令控制。
 *
 * 硬件引脚分配：
 *   [原有引脚 — 保持不变]
 *   - LCD1602 数据口 D0~D7 : P0
 *   - LCD1602 控制口       : RW = P2.5, RS = P2.6, E = P2.7
 *   - DS18B20 单总线 DQ    : P3.7（外接 4.7kΩ 上拉电阻）
 *   - 有源蜂鸣器 BUZZER    : P1.0（低电平有效：0=发声，1=静音）
 *   - 独立按键（原 3 键）  : P1.1=静音/确认(长按切页)，P1.2=加(+)，P1.3=减(-)
 *   - 高温报警红灯 LED_HIGH: P1.4（低电平点亮）
 *
 *   [新增扩展引脚 — 均为空闲 I/O]
 *   - L298N 直流风扇驱动   : P2.0=ENA(PWM)，P2.1=IN1，P2.2=IN2
 *   - 低温加热/继电器输出  : P2.3=HEATER（低电平有效，可接 LED 或继电器）
 *   - 正常/低温状态指示灯  : P1.5=LED_OK(绿)，P1.6=LED_LOW(蓝/黄)（低电平点亮）
 *   - 可选第 4 键（模式键）: P1.7=KEY_MODE（短按切页，长按切自动/手动；不接亦不影响）
 *   - UART 串口通信        : P3.0=RXD，P3.1=TXD（9600bps, 8N1，可接虚拟终端/CH340）
 *============================================================================*/
#include <reg51.h>
#include <intrins.h>

typedef unsigned char uchar;
typedef unsigned int  uint;

/*-------------------- 原有硬件引脚定义（保持兼容） --------------------*/
sbit DQ       = P3^7;   /* DS18B20 单总线数据引脚 */
sbit LCD_RW   = P2^5;   /* LCD1602 读写选择：0=写，1=读 */
sbit LCD_RS   = P2^6;   /* LCD1602 寄存器选择：0=指令，1=数据 */
sbit LCD_E    = P2^7;   /* LCD1602 使能信号 */
sbit BUZZER   = P1^0;   /* 有源蜂鸣器（低电平发声） */
sbit LED_HIGH = P1^4;   /* 高温报警红灯（低电平点亮） */

/*-------------------- 新增扩展引脚定义 --------------------*/
sbit FAN_PWM  = P2^0;   /* L298N ENA：PWM 调速输出（与实训指导书一致） */
sbit FAN_IN1  = P2^1;   /* L298N IN1：风扇正转控制 */
sbit FAN_IN2  = P2^2;   /* L298N IN2：风扇方向控制（常态为 0） */
sbit HEATER   = P2^3;   /* 低温加热输出（低电平开启） */
sbit LED_OK   = P1^5;   /* 温度正常绿灯（低电平点亮） */
sbit LED_LOW  = P1^6;   /* 低温报警蓝/黄灯（低电平点亮） */

/*-------------------- 按键定义（低电平按下） --------------------*/
sbit KEY1_PIN = P1^1;   /* 按键 1：静音/切换设置项（长按切页） */
sbit KEY2_PIN = P1^2;   /* 按键 2：加 / 上调 */
sbit KEY3_PIN = P1^3;   /* 按键 3：减 / 下调 */
sbit KEY4_PIN = P1^7;   /* 按键 4（可选）：短按切页，长按切自动/手动 */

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

/*-------------------- 滤波与串口缓冲常量 --------------------*/
#define FILTER_SIZE    5    /* 5 点中位值平均滤波窗口 */
#define UART_RX_SIZE   8    /* 串口接收环形缓冲区大小 */

/*-------------------- 系统状态与全局数据 --------------------*/
int   temp10;          /* 滤波后当前温度（放大 10 倍，如 250=25.0℃） */
int   prev_temp10;          /* 上一周期温度，用于计算变化趋势 */
int   temp_max10;         /* 运行期间历史最高温度（0.1℃） */
int   temp_min10;         /* 运行期间历史最低温度（0.1℃） */
char  temp_trend;            /* 温度趋势：1=升温('^')，-1=降温('v')，0=平稳('-') */

uchar limit_high; /* 报警与降温上限（℃） */
uchar limit_low;  /* 低温加热下限（℃） */
uchar ctrl_level;            /* 控制级别：1=节能，2=标准，3=强冷 */
uchar manual_pwm;           /* 手动模式风扇占空比（0/25/50/75/100） */
volatile uchar pwm_duty;      /* 当前实时输出 PWM 占空比（0~100） */

uchar ui_page;            /* 当前显示页：0=主监控，1=参数设置，2=极值诊断 */
uchar set_item;            /* 设置页焦点：0=Hi, 1=Lo, 2=Lv, 3=Mode/PWM */
uint  crc_err_cnt;            /* DS18B20 CRC 累计校验失败次数 */

bit   mode_auto;            /* 1=自动闭环调速(AUTO)，0=手动调速(MANU) */
bit   mute;            /* 1=蜂鸣器静音，0=正常报警 */
bit   sensor_ok;            /* 1=传感器在线且校验通过，0=离线/故障 */
bit   crc_ok;            /* 最近一次读取 CRC-8 是否通过 */
bit   stats_valid;            /* 历史极值是否已初始化 */
bit   fan_active;            /* 滞回状态：自动降温风扇是否已激活 */
bit   heat_active;            /* 滞回状态：低温加热是否已激活 */

/* 报警状态：0=正常，1=低温报警，2=高温报警 */
volatile uchar alarm_state;

/* 定时器 0 中断时基变量 */
volatile uchar pwm_cnt;   /* PWM 周期计数器：0~99（10ms 周期 = 100Hz） */
volatile uchar tick_100us;   /* 100us 计数到 10 产生 1ms */
volatile uchar tick_1ms;   /* 1ms 计数到 10 产生 10ms */
volatile uchar beep_10ms;   /* 蜂鸣器节奏计时器（0~999ms） */
volatile bit   flag_10ms;   /* 10ms 调度标志 */

/* 5 点滑动滤波缓冲区 */
int   f_buf[FILTER_SIZE];
uchar f_idx;
uchar f_cnt;

/* 串口接收环形缓冲区 */
volatile uchar rx_buf[UART_RX_SIZE];
volatile uchar rx_head;
volatile uchar rx_tail;

/* LCD1602 初始化指令表（存入 CODE 区节省内部 RAM） */
uchar code lcd_init_cmd[] = {0x38, 0x38, 0x38, 0x0C, 0x06, 0x01};

/*==============================================================================
 * 阻塞短延时模块（仅用于 LCD 初始化与 DS18B20 微秒级时序）
 *============================================================================*/
void delay_ms(uint ms)
{
    uint j;
    for (; ms > 0; ms--)
        for (j = 114; j > 0; j--);
}

void delay_us(uchar n)
{
    while (--n);
}

/*==============================================================================
 * 定时器 0 与串口硬件初始化及中断服务程序
 *============================================================================*/

/*------------------------------------------------------------------------------
 * 函数名：hw_timer_uart_init
 * 功  能：配置 Timer0 为 100us 自动重载中断（PWM + 系统时基），
 *         配置 Timer1 为 9600bps 波特率发生器并开启 UART 收发
 * 晶  振：11.0592MHz（1 机器周期 = 1.085us）
 *         Timer0：256 - 92 = 164 (0xA4) -> 99.83us ≈ 100us
 *         Timer1：0xFD -> 9600bps（0.00% 误差）
 *----------------------------------------------------------------------------*/
void hw_timer_uart_init(void)
{
    TMOD = 0x22;        /* Timer1 模式 2（8位自动重载），Timer0 模式 2（8位自动重载） */
    TH0  = 0xA4;
    TL0  = 0xA4;
    ET0  = 1;           /* 允许 Timer0 中断 */
    TR0  = 1;           /* 启动 Timer0 */

    SCON = 0x50;        /* UART 模式 1（8位数据，可变波特率），允许接收 REN=1 */
    PCON &= 0x7F;       /* SMOD = 0，波特率不倍增 */
    TH1  = 0xFD;        /* 11.0592MHz 下 9600bps 精准初值 */
    TL1  = 0xFD;
    ES   = 1;           /* 允许串口中断 */
    TR1  = 1;           /* 启动 Timer1 */

    EA   = 1;           /* 开启总中断 */
}

/*------------------------------------------------------------------------------
 * 中断号 1：Timer0 100us 中断
 * 功  能：1) 产生 100Hz、100 级分辨率 PWM 驱动 L298N 直流风扇
 *         2) 维护 10ms 系统节拍与分级蜂鸣器鸣叫节奏
 *----------------------------------------------------------------------------*/
void timer0_isr(void) interrupt 1
{
    /* 1. 软件 PWM 产生（周期 100 * 100us = 10ms，即 100Hz） */
    pwm_cnt++;
    if (pwm_cnt >= 100)
        pwm_cnt = 0;

    if (pwm_duty == 0)
    {
        FAN_PWM = 0;
        FAN_IN1 = 0;
        FAN_IN2 = 0;
    }
    else
    {
        FAN_IN1 = 1;
        FAN_IN2 = 0;
        FAN_PWM = (pwm_cnt < pwm_duty) ? 1 : 0;
    }

    /* 2. 1ms / 10ms 系统时基与蜂鸣器变频节拍 */
    tick_100us++;
    if (tick_100us >= 10)
    {
        tick_100us = 0;
        tick_1ms++;
        if (tick_1ms >= 10)
        {
            tick_1ms = 0;
            flag_10ms = 1;

            beep_10ms++;
            if (beep_10ms >= 100)
                beep_10ms = 0;

            /* 蜂鸣器分级节奏：静音或正常时关闭；高温急促双滴，低温缓慢单滴 */
            if (mute || alarm_state == 0)
                BUZZER = ACT_OFF;
            else if (alarm_state == 2)
                BUZZER = (beep_10ms < 12 || (beep_10ms >= 22 && beep_10ms < 34)) ? ACT_ON : ACT_OFF;
            else
                BUZZER = (beep_10ms < 18) ? ACT_ON : ACT_OFF;
        }
    }
}

/*------------------------------------------------------------------------------
 * 中断号 4：UART 串口接收中断（非阻塞写入环形缓冲区）
 *----------------------------------------------------------------------------*/
void uart_isr(void) interrupt 4
{
    uchar next;
    if (RI)
    {
        RI = 0;
        next = (uchar)((rx_head + 1) & (UART_RX_SIZE - 1));
        if (next != rx_tail)
        {
            rx_buf[rx_head] = SBUF;
            rx_head = next;
        }
    }
}

/*==============================================================================
 * 串口发送工具模块（轻量实现，避免 printf 占用大量 Flash）
 *============================================================================*/
void uart_send_byte(uchar dat)
{
    ES = 0;             /* 轮询发送时屏蔽串口中断，防止 TI 误触发 ISR */
    SBUF = dat;
    while (!TI);
    TI = 0;
    ES = 1;
}

void uart_send_str(char code *s)
{
    while (*s)
        uart_send_byte((uchar)(*s++));
}

void uart_send_uint(uchar n)
{
    if (n >= 100) uart_send_byte((uchar)('0' + (n / 100 % 10)));
    if (n >= 10)  uart_send_byte((uchar)('0' + (n / 10 % 10)));
    uart_send_byte((uchar)('0' + (n % 10)));
}

void uart_send_temp10(int t10)
{
    uint a;
    if (t10 < 0)
    {
        uart_send_byte('-');
        a = (uint)(-t10);
    }
    else
    {
        a = (uint)t10;
    }
    uart_send_uint((uchar)(a / 10));
    uart_send_byte('.');
    uart_send_byte((uchar)('0' + (a % 10)));
}

/*------------------------------------------------------------------------------
 * 函数名：uart_report_status
 * 功  能：向串口上位机/虚拟终端上报完整系统状态帧
 * 格  式：T=27.5C H=30 L=20 PWM=40% LV=2 M=AUTO ALM=0 CRC=OK
 *----------------------------------------------------------------------------*/
void uart_report_status(void)
{
    uart_send_str("T=");
    if (sensor_ok)
        uart_send_temp10(temp10);
    else
        uart_send_str("ERR");
    uart_send_str("C H=");
    uart_send_uint(limit_high);
    uart_send_str(" L=");
    uart_send_uint(limit_low);
    uart_send_str(" PWM=");
    uart_send_uint(pwm_duty);
    uart_send_str("% LV=");
    uart_send_byte((uchar)('0' + ctrl_level));
    uart_send_str(mode_auto ? " M=AUTO" : " M=MANU");
    uart_send_str(" ALM=");
    uart_send_byte((uchar)('0' + alarm_state));
    uart_send_str(crc_ok ? " CRC=OK\r\n" : " CRC=ERR\r\n");
}

/*==============================================================================
 * LCD1602 液晶显示驱动模块
 *============================================================================*/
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

#define lcd_cmd(c)  lcd_write((c), 0)
#define lcd_data(d) lcd_write((d), 1)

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

/*==============================================================================
 * DS18B20 单总线驱动 + Dallas CRC-8 校验 + 5 点中位值平均滤波
 * 说  明：每个 1-Wire 原子操作短暂关闭 EA，防止 Timer0 中断破坏微秒时序
 *============================================================================*/
bit ds_reset(void)
{
    bit ack;
    EA = 0;
    DQ = 1; delay_us(4);
    DQ = 0; delay_us(240);      /* 拉低约 500us 复位脉冲 */
    DQ = 1; delay_us(30);       /* 释放约 70us 等待存在脉冲 */
    ack = DQ;
    EA = 1;
    delay_us(200);
    return ack;
}

void ds_write(uchar dat)
{
    uchar i;
    for (i = 0; i < 8; i++)
    {
        EA = 0;
        DQ = 0; _nop_(); _nop_();
        DQ = (dat & 0x01);
        delay_us(30);
        DQ = 1;
        EA = 1;
        dat >>= 1;
        _nop_();
    }
}

uchar ds_read(void)
{
    uchar i, dat = 0;
    for (i = 0; i < 8; i++)
    {
        dat >>= 1;
        EA = 0;
        DQ = 0; _nop_(); _nop_();
        DQ = 1; _nop_(); _nop_(); _nop_();
        if (DQ) dat |= 0x80;
        delay_us(25);
        EA = 1;
    }
    return dat;
}

/* 标准 Dallas/Maxim 1-Wire CRC-8（多项式 x^8 + x^5 + x^4 + 1，反转 0x8C） */
uchar ds_crc8(uchar data *buf, uchar len)
{
    uchar crc = 0;
    uchar i, j, inbyte, mix;
    for (i = 0; i < len; i++)
    {
        inbyte = buf[i];
        for (j = 0; j < 8; j++)
        {
            mix = (uchar)((crc ^ inbyte) & 0x01);
            crc >>= 1;
            if (mix)
                crc ^= 0x8C;
            inbyte >>= 1;
        }
    }
    return crc;
}

bit ds_start(void)
{
    if (ds_reset())
        return 0;
    ds_write(DS_CMD_SKIP_ROM);
    ds_write(DS_CMD_CONVERT_T);
    return 1;
}

/* 读取完整 9 字节暂存器并执行 CRC-8 校验 */
bit ds_read_raw_crc(int data *raw)
{
    uchar sp[9];
    uchar i;
    uchar all_ff = 1;

    if (ds_reset())
        return 0;

    ds_write(DS_CMD_SKIP_ROM);
    ds_write(DS_CMD_READ_SCRATCH);

    for (i = 0; i < 9; i++)
    {
        sp[i] = ds_read();
        if (sp[i] != 0xFF)
            all_ff = 0;
    }

    if (all_ff)
    {
        crc_ok = 0;
        return 0;
    }

    if (ds_crc8(sp, 8) != sp[8])
    {
        crc_ok = 0;
        if (crc_err_cnt < 999)
            crc_err_cnt++;
        return 0;
    }

    crc_ok = 1;
    *raw = (int)(((uint)sp[1] << 8) | sp[0]);
    return 1;
}

int ds_raw_to_temp10(int raw)
{
    if (raw >= 0) return (raw * 5 + 4) / 8;
    else          return (raw * 5 - 4) / 8;
}

/* 5 点滑动中位值平均滤波：去掉 1 个最大值与 1 个最小值后求平均 */
int filter_temp(int sample)
{
    uchar i;
    int vmin, vmax;
    int sum;

    f_buf[f_idx] = sample;
    f_idx++;
    if (f_idx >= FILTER_SIZE)
        f_idx = 0;
    if (f_cnt < FILTER_SIZE)
        f_cnt++;

    if (f_cnt < 3)
    {
        sum = 0;
        for (i = 0; i < f_cnt; i++)
            sum += f_buf[i];
        return sum / f_cnt;
    }

    vmin = f_buf[0];
    vmax = f_buf[0];
    sum  = 0;
    for (i = 0; i < f_cnt; i++)
    {
        if (f_buf[i] < vmin) vmin = f_buf[i];
        if (f_buf[i] > vmax) vmax = f_buf[i];
        sum += f_buf[i];
    }
    return (sum - vmin - vmax) / (f_cnt - 2);
}

/*==============================================================================
 * 智能闭环温控与三色状态指示模块
 *============================================================================*/
void update_control(void)
{
    int hi10, lo10, diff;
    int calc_pwm;
    uchar base_pwm, slope;

    if (!sensor_ok)
    {
        /* 传感器离线保护：关闭风扇与加热器，红灯常亮提示故障 */
        pwm_duty    = 0;
        fan_active  = 0;
        heat_active = 0;
        HEATER      = ACT_OFF;
        LED_HIGH    = ACT_ON;
        LED_OK      = ACT_OFF;
        LED_LOW     = ACT_OFF;
        alarm_state = 2;
        return;
    }

    hi10 = (int)limit_high * 10;
    lo10 = (int)limit_low  * 10;

    /* 1. 判定高/低温报警与三色状态 LED */
    if (temp10 > hi10)
    {
        alarm_state = 2;
        LED_HIGH = ACT_ON;
        LED_OK   = ACT_OFF;
        LED_LOW  = ACT_OFF;
    }
    else if (temp10 < lo10)
    {
        alarm_state = 1;
        LED_HIGH = ACT_OFF;
        LED_OK   = ACT_OFF;
        LED_LOW  = ACT_ON;
    }
    else
    {
        alarm_state = 0;
        LED_HIGH = ACT_OFF;
        LED_OK   = ACT_ON;
        LED_LOW  = ACT_OFF;
    }

    /* 2. 手动模式：直接输出手动设定 PWM，关闭自动加热 */
    if (!mode_auto)
    {
        pwm_duty    = manual_pwm;
        heat_active = 0;
        HEATER      = ACT_OFF;
        return;
    }

    /* 3. 自动模式 — 低温加热滞回控制 */
    if (temp10 < lo10)
        heat_active = 1;
    else if (temp10 >= lo10 + HYST_TEMP10)
        heat_active = 0;

    HEATER = heat_active ? ACT_ON : ACT_OFF;

    /* 4. 自动模式 — 分级比例调速 + 滞回防抖 */
    if (ctrl_level == 1)
    {
        /* Lv1 节能：超上限起转 30%，每超 1℃ +7% */
        base_pwm = 30;
        slope    = 7;
    }
    else if (ctrl_level == 2)
    {
        /* Lv2 标准：超上限起转 40%，每超 1℃ +10% */
        base_pwm = 40;
        slope    = 10;
    }
    else
    {
        /* Lv3 强冷：超上限起转 55%，每超 1℃ +15%，且提前 2℃ 微风预冷 */
        base_pwm = 55;
        slope    = 15;
    }

    /* 滞回启停判定 */
    if (temp10 >= hi10)
        fan_active = 1;
    else if (temp10 <= hi10 - HYST_TEMP10)
        fan_active = 0;

    if (fan_active)
    {
        diff = temp10 - hi10;
        if (diff < 0) diff = 0;
        calc_pwm = (int)base_pwm + (diff * (int)slope) / 10;
        if (calc_pwm > 100) calc_pwm = 100;
        pwm_duty = (uchar)calc_pwm;
    }
    else if (ctrl_level == 3 && temp10 >= hi10 - 20 && !heat_active)
    {
        /* 强冷模式下，距上限 2℃ 以内开启 25% 预冷微风 */
        pwm_duty = 25;
    }
    else
    {
        pwm_duty = 0;
    }
}

/*==============================================================================
 * 多页面 LCD1602 界面刷新模块（严格 16 列防闪烁排版）
 *============================================================================*/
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

/*==============================================================================
 * 按键动作分发与非阻塞短按/长按扫描（每 10ms 调用一次）
 *============================================================================*/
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
                    /* 长按 K1：切换显示页面（3 键硬件也能操作全部功能） */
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

/*==============================================================================
 * 串口上位机指令解析模块
 * 支持指令（ASCII 字符，大小写不敏感）：
 *   'U' / 'D' : 报警上限 +1 / -1℃
 *   '[' / ']' : 低温下限 -1 / +1℃
 *   '1'/'2'/'3': 切换控制级别 Lv1 / Lv2 / Lv3
 *   'A' / 'S' : 切换自动(AUTO) / 手动(MANU)模式
 *   '+' / '-' : 手动模式下 PWM +25% / -25%
 *   'M'       : 静音切换
 *   'R'       : 重置历史极值与 CRC 错误计数
 *   '?'       : 立即返回当前完整状态帧
 *============================================================================*/
void process_uart_cmd(void)
{
    uchar ch;
    bit   updated = 0;

    while (rx_tail != rx_head)
    {
        ch = rx_buf[rx_tail];
        rx_tail = (uchar)((rx_tail + 1) & (UART_RX_SIZE - 1));

        if (ch >= 'a' && ch <= 'z')
            ch = (uchar)(ch - 'a' + 'A');

        switch (ch)
        {
            case 'U': updated |= adj_high(1);  break;
            case 'D': updated |= adj_high(-1); break;
            case ']': updated |= adj_low(1);   break;
            case '[': updated |= adj_low(-1);  break;
            case '1': case '2': case '3': ctrl_level = (uchar)(ch - '0'); updated = 1; break;
            case 'A': mode_auto  = 1; updated = 1; break;
            case 'S': mode_auto  = 0; updated = 1; break;
            case '+': updated |= adj_pwm(1);   break;
            case '-': updated |= adj_pwm(-1);  break;
            case 'M': mute = !mute; updated = 1; break;
            case 'R': reset_stats(); updated = 1; break;
            case '?': uart_report_status(); break;
            default:  break;
        }
    }

    if (updated)
    {
        update_control();
        refresh_lcd();
        uart_report_status();
    }
}

/*==============================================================================
 * 主程序入口（非阻塞 10ms 时间片调度架构）
 *============================================================================*/
void apply_temp_raw(int raw_temp)
{
    int filtered = filter_temp(ds_raw_to_temp10(raw_temp));
    if (stats_valid)
    {
        if (filtered > prev_temp10 + 1)      temp_trend = 1;
        else if (filtered < prev_temp10 - 1) temp_trend = -1;
        else                                 temp_trend = 0;
        prev_temp10 = temp10;
        temp10      = filtered;
        if (temp10 > temp_max10) temp_max10 = temp10;
        if (temp10 < temp_min10) temp_min10 = temp10;
    }
    else
    {
        temp10      = filtered;
        prev_temp10 = filtered;
        temp_max10  = filtered;
        temp_min10  = filtered;
        temp_trend  = 0;
        stats_valid = 1;
    }
    sensor_ok = 1;
}

void main(void)
{
    uchar conv_ticks   = 0;
    uchar report_ticks = 0;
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
    lcd_str("PWM+CRC+UART v2 ");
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

    /* 3. 启动 Timer0 (100Hz PWM + 10ms 时基) 与 UART (9600bps) */
    hw_timer_uart_init();
    uart_send_str("Smart Temp Ctrl Ready. Cmd: U/D [/] 1/2/3 A/S +/- M R ?\r\n");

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
        /* 随时响应串口上位机指令 */
        process_uart_cmd();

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

        /* 每 100 * 10ms = 1000ms 向串口上报一次实时状态 */
        report_ticks++;
        if (report_ticks >= 100)
        {
            report_ticks = 0;
            uart_report_status();
        }
    }
}
