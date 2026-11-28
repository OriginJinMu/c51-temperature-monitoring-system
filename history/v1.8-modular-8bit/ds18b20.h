/*==============================================================================
 * 文件名称：ds18b20.h
 * 模块功能：DS18B20 单总线驱动 + Dallas CRC-8 校验 + 5 点滑动滤波接口声明
 *============================================================================*/
#ifndef __DS18B20_H__
#define __DS18B20_H__

#include "config.h"

bit   ds_reset(void);
void  ds_write(uchar dat);
uchar ds_read(void);
uchar ds_crc8(uchar data *buf, uchar len);
bit   ds_start(void);
bit   ds_read_raw_crc(int data *raw);
int   ds_raw_to_temp10(int raw);
int   filter_temp(int sample);
void  apply_temp_raw(int raw_temp);

#endif /* __DS18B20_H__ */
