# 版本演进记录 (Changelog)

本项目完整记录了从基础温度报警器（`v1.0`）经历功能扩展（`v1.5` ~ `v1.8`）再到极简高稳硬件重构、分块教学整理、工程定型与**课程答辩通过完全体归档（`v2.0` ~ `v3.0`）**的全流程演进。

---

## `[v3.0-defense-complete]` - 2026-12-01
### 答辩通过完全体定型与全量资产最终归档
- **课程答辩顺利通过**：完成整机闭环软硬件联调与现场答辩，正式发布 **`v3.0-defense-complete`** 完全体定型版。
- **嘉立创 EDA 与 Proteus 8 图纸同步更新**：
  - 更新单页总图工程（[`hardware/lceda-total/`](./hardware/lceda-total/)：`温度检测系统.eprj3`、`P1.esch2`、`SCH_Schematic1_1-P1_2026-11-30.png`）及双层 PCB 2D 视图（`PCB_PCB1_2026-12-01.png`、`2D_PCB1_2026-12-01.png`）；
  - 更新七分框模块化原理图（[`hardware/lceda-modular/`](./hardware/lceda-modular/)：`温度检测系统_分图.eprj3`、`00_模块化分框总图.esch2`、`02_单片机最小系统.esch2`、`SCH_模块化总图_1-00_模块化分框总图_2026-11-30.png`）；
  - 更新 Proteus 8 工程 [`simulation/proteus/温度检测系统.pdsprj`](./simulation/proteus/温度检测系统.pdsprj) 并新增 1-bit 高清黑白仿真图 [`assets/proteus-schematic-v3-bw.png`](./assets/proteus-schematic-v3-bw.png)。
- **全套 9 组全彩高清硬件模块实拍更新**：更新 [`assets/components/`](./assets/components/) 原有 7 组模块实拍图（已去 EXIF 与自适应缩放），并新增 [`CH340烧录模块.jpg`](./assets/components/CH340烧录模块.jpg) 与 [`三色直插LED.jpg`](./assets/components/三色直插LED.jpg)。
- **新增《答辩完全体最终版（公开脱敏版）》技术报告**：[`docs/report/`](./docs/report/) 新增 `.docx` 与 `.pdf`（45 幅原始插图剔除团队合照后保留 36 幅纯技术插图、25 张表格，完整收录第 7 章《答辩问题》实录）。
- **同步私有归档子模块与包发布**：同步 `private/` 子模块至 `v3.0-defense-complete`（含第 10~14 份 Word 历史、9 张原图与答辩完全体私有归档），更新 [`package.json`](./package.json) 至 `v3.0.0` 并发布 GitHub Packages 与 GitHub Release。

---

## `[v2.3-bw-print-final2]` - 2026-11-30
### 黑白打印精简最终版2报告与发行包同步
- **新增黑白打印精简最终版2（公开脱敏版）**：[`docs/report/`](./docs/report/) 新增 `.docx` 与 `.pdf`（26 页，共 32 幅纯黑白无灰底技术插图），保留 `2.3 温度数据格式与定点换算` 无灰底位权结构图（`图 2-1`）及独立三线公式 `(2-1)`，并保留 DS18B20（`图 3-6`）、LCD1602 四位精简接线（`图 3-10`）与 L298N（`图 3-16`）纯黑白无灰底引脚接口图。
- **同步私有归档子模块与包元数据**：更新 `private/` 子模块指向至 `v2.3-bw-print-final2`，并新增 [`package.json`](./package.json)（`@originjinmu/c51-temperature-monitoring-system@2.3.0`）用于 GitHub Packages 打包归档。

---

## `[v2.2-eda-and-components-update]` - 2026-11-30
### 工程图纸修订与元器件实物建档
- **嘉立创 EDA 工程同步修订**：更新单页总图（[`hardware/lceda-total/`](./hardware/lceda-total/)：`温度检测系统.eprj3`、`P1.esch2`）与七分框模块化原理图（[`hardware/lceda-modular/`](./hardware/lceda-modular/)：`温度检测系统_分图.eprj3`、`00_模块化分框总图.esch2`）。
- **新增实物单模块高清图集**：在 [`assets/components/`](./assets/components/) 收录最小系统板、DS18B20 温度传感器、LCD1602 液晶屏、L298N 电机驱动模块、直流马达、电池盒与蜂鸣器模块 7 张实拍图。
- **发行成果全面归档**：将 `v1.0` ~ `v2.2` 全部历史与最新成果打包发布至 GitHub Releases，支持一键下载任意版本固件、原理图与教学文档。

---

## `[v2.1-modular-4bit-and-tutorials]` - 2026-11-28
### 分模块源码对齐 4 位总线与教学文档补充
- **分块源码升级至 v2.0 硬件方案**：将 [`firmware/modular/`](./firmware/modular/) 下 16 个分模块文件（`config.h`、`main.c`、`ds18b20.c/h`、`lcd1602.c/h`、`timer_pwm.c/h`、`control.c/h`、`key.c/h`、`ui.c/h`、`delay.c/h`）全面同步为 **4 位 LCD（`P3.2~P3.5`、`RW=GND`）与 `FAN_PWM=P2.5`** 接线方案，与 `firmware/complete/object.c` 完全对齐。
- **历史 8 位分块版归档**：将原 `v1.8` 8 位 LCD 分模块源码完整备份至 [`history/v1.8-modular-8bit/`](./history/v1.8-modular-8bit/)。
- **新增初学者分步讲解文档**：在 [`docs/tutorials/`](./docs/tutorials/) 收录《代码逐模块讲解（初学者版）》与《元器件与接口时序讲解》（已确认无个人敏感信息）。

---

## `[v2.0-final]` - 2026-11-28
### 新增与归档
- 新增完整公开脱敏技术报告：[`docs/report/`](./docs/report/)（`.docx` + `.pdf`，GB/T 7713 排版规范，含 39 幅图、17 张三线表、17 篇参考文献与 1053 行源码附录）。
- 完善 `README.md` 与 `CHANGELOG.md`，补充硬件演进对照表、嘉立创 EDA 原理图/双层 PCB/3D 预览及实物图集。
- 通过中性路径 [`private/`](./.gitmodules) 挂载私有归档子模块（包含完整 Word 演进时间链、双口径报告及私有资料）。

---

## `[v2.0-hardware-and-firmware]` - 2026-11-27
### 硬件工程与极简抗干扰重构（4 位 LCD 精简稳固版）
- **LCD1602 四位总线重构**：数据线由 `P0.0~P0.7`（8 位）重构为 **`P3.2~P3.5`（4 位，D4~D7）**，`RW` 直接接地，`V0` 经 `1.5 kΩ` 固定电阻接地，彻底省去 `P0` 外接排阻与电位器接触不良隐患。
- **L298N 独立电源隔离供电**：`L298N` 驱动芯片功率端 `VS` 接入独立电源模块（电池盒）并与单片机共地，避免直流散热风扇启停浪涌拉低主控 5V 母线；释放 `P2.5` 作为 `ENA` PWM 调速输入。
- **嘉立创 EDA 专业版全套工程**：新增单页总原理图 + 3D/双层 PCB（[`hardware/lceda-total/`](./hardware/lceda-total/)）及 7 模块分框原理图（[`hardware/lceda-modular/`](./hardware/lceda-modular/)）。
- **最终版 C51 固件 (`firmware/complete/object.c`)**：1053 行高内聚固件，Keil C51 编译 **0 Error / 0 Warning**（`data=60.5`, `code=3352` 字节），集成上电 780 ms 预转换屏蔽 `85.0℃` 假象、临界区关中断单总线时序、Dallas CRC-8 校验、5 点滑动中位值平均滤波、100 Hz/100 级软件 PWM 与 0.5 ℃ 滞回防抖。

---

## `[v1.8-modular-firmware]` - 2026-11-26
### 模块化功能扩展版
- 新增 16 文件分模块 C51 源码（8 位 LCD + `P2.0` ENA，现已归档至 [`history/v1.8-modular-8bit/`](./history/v1.8-modular-8bit/)）。
- 新增最新 Proteus 8 闭环调速仿真工程（[`simulation/proteus/温度检测系统.pdsprj`](./simulation/proteus/温度检测系统.pdsprj)）及高清原理图（[`assets/proteus-schematic-v2.png`](./assets/proteus-schematic-v2.png)）。
- 同步留存增强复杂度 UART 中间版本源码 [`firmware/complete/object_utf8.c`](./firmware/complete/object_utf8.c)（Timer1 9600bps 串口上报 + 8 位 LCD + `P2.0` ENA）。

---

## `[v1.5-legacy-proteus]` - 2026-11-24
### 过渡扩展与参考资料归档
- 归档初期扩展版 Proteus 仿真草图 [`history/v1.5-proteus-legacy/温度检测系统（旧图）.pdsprj`](./history/v1.5-proteus-legacy/温度检测系统（旧图）.pdsprj)。
- 整理芯片数据手册与接口文档（[`docs/datasheets/`](./docs/datasheets/)、[`docs/lcd1602-ref/`](./docs/lcd1602-ref/)）及 BOM 器材表（[`docs/BOM_器材表.xlsx`](./docs/BOM_器材表.xlsx)）。

---

## `[v1.0-basic]` - 2026-11-22
### 初始基础版本
- 基于 AT89C51 + DS18B20 + 8 位 LCD1602（`P0`）+ 3 按键 + 单路红灯与有源蜂鸣器，实现基础测温与超限报警功能（已完整归档至 [`history/v1.0-basic/`](./history/v1.0-basic/)）。
