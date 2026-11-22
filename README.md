# 基于 51 单片机的温度检测与超限报警系统

![Proteus 仿真电路原理图](./assets/schematic.png)

## 项目简介

本项目基于经典 **8051 架构单片机（AT89C51 / STC89C52，晶振 11.0592MHz）**，结合 **DS18B20 单总线数字温度传感器**、**LCD1602 (LM016L) 液晶屏**、**有源蜂鸣器与 LED 声光报警电路** 以及 **3 路非阻塞独立按键**，实现高精度实时测温、可调超限声光报警与一键静音控制。仓库包含完整的 **Keil C51 源码与工程**、**可直接仿真的 HEX 固件** 以及 **Proteus 仿真工程文件**。

---

## 核心特性

* **0.1℃ 高精度测温与负温补码处理**：基于 DS18B20 12 位分辨率原始 16 位补码数据（`1/16 ℃`），通过定点四舍五入运算换算为 `0.1℃` 精度显示，兼容 `-55.0℃ ~ +125.0℃` 正负温度显示。
* **传感器断线容错保护**：每次采集均校验 DS18B20 总线应答脉冲；若未检测到器件或通信异常，第 1 行提示 `No sensor!`，并立即安全关闭 LED 与蜂鸣器报警。
* **800ms 测温等待期间非阻塞按键扫描**：温度转换等待周期（`80 × 10ms = 800ms`，完全覆盖 12 位转换最大耗时 `750ms`）内每 `10ms` 轮询一次按键，并通过静态状态锁 `key_locked` 防止长按连发且不阻塞主测温流程。
* **可调上限与独立静音（MUTE）**：报警阈值支持 `0℃ ~ 125℃` 步进调节（上电默认 `30℃`）；按下静音键后第 2 行显示 `MUTE` 仅关闭蜂鸣器发声，温度超限时 LED 指示灯仍保持常亮提醒。
* **无闪烁局部刷新**：LCD1602 第 1 行显示 `Temp: XX.X°C`，第 2 行显示 `Max:XX°C` 及 `MUTE` 状态，仅以固定坐标空格覆写，避免整屏清屏引起的闪烁。

---

## 硬件引脚分配

| 模块 / 器件 | 单片机引脚 | 外围电路说明 | 功能描述 |
| :--- | :--- | :--- | :--- |
| **LCD1602 数据口 D0~D7** | `P0.0 ~ P0.7` | 外接 `RP1 (RESPACK-8)` 排阻上拉至 `+5V` | 8 位并行数据总线（对应原理图 `LCD1 LM016L`） |
| **LCD1602 控制线** | `P2.6` / `P2.5` / `P2.7` | `RS = P2.6`、`RW = P2.5`、`E = P2.7` | 寄存器选择、读写选择与使能锁存 |
| **DS18B20 温度传感器** | `P3.7` | `DQ` 经 `R3 (4.7kΩ)` 上拉至 `+5V` | 单总线通信接口（对应原理图 `U2 DS18B20`） |
| **蜂鸣器报警输出** | `P1.0` | 经 `R4 (1kΩ)` 驱动 PNP 三极管 `Q1` | 低电平有效（`0` 发声，`1` 静音） |
| **报警指示 LED** | `P1.4` | 串联 `R5 (330Ω)` 接 `+5V` | 低电平有效（`0` 点亮，`1` 熄灭） |
| **静音切换按键** | `P1.1` | 低电平有效，按下接地 | 切换蜂鸣器静音状态（`MUTE`） |
| **上限 +1℃ 按键** | `P1.2` | 低电平有效，按下接地 | 报警温度上限 `+1℃`（上限 `125℃`） |
| **上限 -1℃ 按键** | `P1.3` | 低电平有效，按下接地 | 报警温度上限 `-1℃`（下限 `0℃`） |
| **时钟与复位电路** | `XTAL1/2`、`RST` | `X1 = 11.0592MHz` + `C1/C2 = 33pF`；复位 `C3 = 10uF`、`R1 = 200Ω`、`R2 = 10kΩ` | 系统主时钟与上电/按键手动复位 |

---

## 软件模块与编译信息

主程序位于 [`keil/object.c`](./keil/object.c)（493 行模块化注释源码），包含以下 5 个功能模块：

1. **延时模块**（`delay_ms` / `delay_us`）：针对 `11.0592MHz`、12T 51 单片机校准的毫秒与微秒级时序延时。
2. **LCD1602 液晶驱动模块**（`lcd_write` / `lcd_init` / `lcd_pos` / `lcd_str` / `lcd_num`）：8 位并行初始化及字符/整数格式化输出。
3. **DS18B20 单总线驱动模块**（`ds_reset` / `ds_write` / `ds_read` / `ds_start` / `ds_read_raw` / `ds_raw_to_temp10`）：严格单总线复位、跳过 ROM (`0xCC`)、温度转换 (`0x44`)、读取暂存器 (`0xBE`) 及补码换算。
4. **界面显示与报警控制模块**（`show_temp` / `show_no_sensor` / `show_limit` / `check_alarm`）：局部刷新温度与阈值，严格按照 `sensor_ok && temp10 > limit * 10` 执行声光报警控制。
5. **非阻塞按键扫描模块**（`scan_keys`）：消抖识别合法单键值并忽略无效多键组合。

> **Keil C51 编译结果**：基于 Keil μVision V5.38.0.0（C51 V9.60.7.0）编译通过，**0 Error(s), 0 Warning(s)**，资源占用：`data = 20.5`，`xdata = 0`，`code = 1661` 字节（已随仓提供 [`keil/Objects/object.hex`](./keil/Objects/object.hex)）。

---

## 运行与仿真指南

### 1. Proteus 仿真运行
1. 使用 Proteus 打开 [`proteus/温度检测系统.pdsprj`](./proteus/温度检测系统.pdsprj)。
2. 双击主控芯片 `U1 (AT89C51)`，在 **Program File** 中选择本仓库的 [`keil/Objects/object.hex`](./keil/Objects/object.hex)，确认 **Clock Frequency** 为 `11.0592MHz`。
3. 点击左下角运行按钮启动仿真：
   * 点击 `U2 (DS18B20)` 上的红/蓝温度调节箭头可模拟环境升温与降温；
   * 温度高于默认上限 `30.0℃` 时，LED 点亮且蜂鸣器报警；可通过左侧 3 个独立按键调节上限或切换静音。

### 2. Keil C51 二次开发
* 使用 Keil μVision 打开 [`keil/object.uvproj`](./keil/object.uvproj) 即可修改与重新编译固件。
* 为便于 GitHub 网页端无乱码阅读，[`keil/object.c`](./keil/object.c) 已统一转换为 **UTF-8** 编码；在 Keil μVision 编辑器中打开时，建议在 `Edit → Configuration → Editor → Encoding` 中选择 `Encode in UTF-8 without signature`。

---

## 完整源码长图预览

<details>
<summary>点击展开完整源码长图预览（assets/code-overview.png）</summary>

![完整源码长图](./assets/code-overview.png)

</details>

---

## 项目目录结构

```text
c51-temperature-monitoring-system/
├── assets/
│   ├── schematic.png         # Proteus 电路原理图高清截图
│   ├── code-overview.png     # 完整源码长图预览
│   └── gemini-neon-avatar.jpg # 共同创作者 Gemini-Neon 头像
├── keil/
│   ├── Objects/
│   │   └── object.hex        # 已编译生成的 51 单片机烧录/仿真固件
│   ├── STARTUP.A51           # 8051 启动汇编文件
│   ├── object.c              # 主程序源码（493 行 UTF-8）
│   ├── object.uvopt          # Keil 工程选项配置
│   └── object.uvproj         # Keil μVision 工程文件
├── proteus/
│   └── 温度检测系统.pdsprj   # Proteus 仿真工程文件
├── .gitignore
├── LICENSE                   # MIT License
└── README.md
```

---

## 作者与共同创作者 (Authors & Contributors)

| 头像 | 角色 | 名称 | 主页 / 联系 |
| :---: | :--- | :--- | :--- |
| <img src="https://github.com/OriginJinMu.png" width="56" height="56" alt="OriginJinMu" /> | **作者 (Author)** | **OriginJinMu** | [@OriginJinMu](https://github.com/OriginJinMu) |
| <img src="./assets/gemini-neon-avatar.jpg" width="56" height="56" alt="Gemini-Neon Avatar" /> | **共同创作者 (Co-author)** | **Gemini-Neon** | `antigravity@google.com` |
