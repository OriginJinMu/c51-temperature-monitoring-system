/*==============================================================================
 * 文件名称：ds18b20.c
 * 模块功能：DS18B20 单总线驱动 + Dallas CRC-8 校验 + 5 点中位值平均滤波
 * 硬件连接：DQ = P3.7，外接 4.7kΩ 上拉电阻到 +5V；DS18B20 采用外部 +5V 供电
 * 说    明：每个 1-Wire 原子操作短暂关闭 EA，防止 Timer0 中断破坏微秒时序
 *============================================================================*/
#include "ds18b20.h"
#include "delay.h"

/* 5 点滑动滤波缓冲区（只在本文件内使用） */
static int   f_buf[FILTER_SIZE];
static uchar f_idx;
static uchar f_cnt;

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

/* 更新当前滤波温度、变化趋势与历史极值统计 */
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
