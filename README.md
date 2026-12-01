# 基于 51 单片机的智能闭环温度监测与 PWM 调速控制系统

> **状态定型：项目已顺利通过课程答辩 · `v3.0-defense-complete` 完全体最终归档**

![Proteus 8 闭环温控仿真总图](./assets/proteus-schematic-v2.png)

## 项目简介

本项目是一套围绕 **STC89C52RC / AT89C51（11.0592 MHz 仿真 / 12 MHz 实物最小系统底板）** 打造的**智能闭环温度监测与 PWM 风冷调速控制系统**，历经 **`v1.0` 基础报警版 → `v1.5/v1.8` 模块化闭环扩展版 → `v2.0` 4 位 LCD 极简稳固工程版 → `v2.1` 分模块对齐与教程版 → `v2.2` 嘉立创 EDA 修订与元器件实物建档版 → `v2.3` 黑白打印精简最终版2 → `v3.0` 答辩通过完全体最终版** 的完整迭代（详见 [CHANGELOG.md](./CHANGELOG.md)）。

系统集成了 **DS18B20 单总线数字测温（Dallas CRC-8 校验 + 5 点滑动中位值平均滤波）**、**4 位精简总线 LCD1602 三页无闪烁菜单**、**4 路独立按键（短按/长按/连发）**、**三色直插式温区 LED 与分级蜂鸣器报警**，以及由**独立电源模块供电共地的 L298N 双全桥直流风扇 100 Hz/100 级软件 PWM 调速**。所有里程碑版本均已打包发布至 **[GitHub Releases（发行成果）](https://github.com/OriginJinMu/c51-temperature-monitoring-system/releases)**，可直接下载整包源码、HEX 固件、EDA 工程与教学文档。

---

## 版本演进与对比（v1.0 → v3.0）

| 版本标签 | 时间 | 定位说明 | LCD1602 接口 | 电机驱动与新增成果 | 源码/图纸位置 |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **`v1.0-basic`** | 2026-11-22 | 初始基础报警版 | 8 位总线（`P0` 需上拉排阻） | 无电机调速，仅超温红灯 + 蜂鸣器 | [`history/v1.0-basic/`](./history/v1.0-basic/) |
| **`v1.5-legacy-proteus`** | 2026-11-24 | 早期扩展仿真过渡 | 8 位总线（旧版 Proteus 草图） | 早期闭环接口扩展验证 + 芯片手册/BOM | [`history/v1.5-proteus-legacy/`](./history/v1.5-proteus-legacy/) |
| **`v1.8-modular-firmware`** | 2026-11-26 | 模块化闭环扩展版 | 8 位总线（`P0` + `RW=P2.5`） | 新增 L298N PWM（`P2.0`）、三级控温、滞回、三页 UI | [`history/v1.8-modular-8bit/`](./history/v1.8-modular-8bit/) & [`simulation/proteus/`](./simulation/proteus/) |
| **`v2.0-hardware-and-firmware`** | 2026-11-27 | 极简稳固工程定型 | **4 位总线（`P3.2~P3.5`，`RW=GND`）** | 释放 `P2.5` 作 L298N `ENA`，独立电源共地 + 嘉立创 EDA | [`firmware/complete/`](./firmware/complete/) & [`hardware/`](./hardware/) |
| **`v2.0-final`** | 2026-11-28 | 公开脱敏技术报告 | 同 `v2.0` | 新增 GB/T 7713 公开脱敏完整技术报告（PDF/DOCX） | [`docs/report/`](./docs/report/) |
| **`v2.1-modular-4bit-and-tutorials`** | 2026-11-28 | 分块代码同步与教程 | **4 位总线（全模块同步 v2.0）** | 16 文件分块源码升级至 4 位 LCD + 两份逐模块教学讲义 | [`firmware/modular/`](./firmware/modular/) & [`docs/tutorials/`](./docs/tutorials/) |
| **`v2.2-eda-and-components-update`** | 2026-11-30 | EDA 与实物模块建档 | 同 `v2.0 / v2.1` | 嘉立创 EDA 总图/分图修订 + 7 组实物模块特写照片建档 | [`hardware/`](./hardware/) & [`assets/components/`](./assets/components/) |
| **`v2.3-bw-print-final2`** | 2026-11-30 | 黑白打印精简最终版2 | 同 `v2.0 ~ v2.2` | 黑白打印精简最终版2公开报告、同步私有子模块与 npm 元数据 | [`docs/report/`](./docs/report/) & [`package.json`](./package.json) |
| **`v3.0-defense-complete`** | **2026-12-01** | **答辩通过完全体（当前最新版）** | 同 `v2.0 ~ v2.3` | **课程答辩顺利通过**：同步 11-30/12-01 EDA/PCB/Proteus 图纸、9 组全彩高清硬件实拍、公开脱敏《答辩完全体最终版》报告（含第 7 章答辩实录）与 `v3.0.0` 包归档 | [`docs/report/`](./docs/report/) & [`hardware/`](./hardware/) |

---

## 最终版（v2.0 ~ v3.0）硬件引脚分配

| 模块 / 器件 | 单片机引脚 | 外围电路与工程优化说明 | 功能描述 |
| :--- | :--- | :--- | :--- |
| **LCD1602 数据口 D4~D7** | `P3.2 ~ P3.5` | 4 位半字节总线，利用 P3 内置弱上拉，**省去 P0 上拉排阻** | 16×2 字符三页状态显示（`D0~D3` 悬空） |
| **LCD1602 控制与偏置** | `RS=P2.6`、`E=P2.7` | `RW` 直接接 `GND`；对比度 `V0` 经 **`10 kΩ` 电位器 `PR1`** 调节 | 消除飞线读写冲突，稳定调节液晶对比度 |
| **DS18B20 温度传感器** | `P3.7` | `DQ` 经 `4.7 kΩ` 上拉至 `+5 V`，外部独立供电 | 1-Wire 单总线采集（`-55 ℃ ~ +125 ℃`） |
| **L298N 直流风扇驱动** | `ENA=P2.5`、`IN1=P2.1`、`IN2=P2.2` | **L298N `VS` 接入独立电源模块**并与单片机共地；`ENA` 拔掉跳线帽仅接外侧使能脚 | 100 Hz / 100 级软件 PWM 无级调速 |
| **低温加热指示执行输出** | `P2.3` | 接黄色直插式 LED `D4`（低电平有效） | 温度低于下限 `Lo` 时触发加热指示 |
| **三色直插式温区 LED 指示** | `P1.4` / `P1.5` / `P1.6` | 红/绿/黄（仿真为蓝）直插 LED 经 `330 Ω` 限流接 `+5 V`（低电平点亮） | `D1` 红（高温）/ `D2` 绿（正常）/ `D3` 低温指示 |
| **有源蜂鸣器报警** | `P1.0` | 经 `1 kΩ` 电阻驱动 PNP 三极管 `Q1 (SS8550)` | 高温急促双响、低温缓慢单响 |
| **4 路独立轻触按键** | `P1.1` / `P1.2` / `P1.3` / `P1.7` | 低电平有效，支持短按、长按与连发 | `K1` 静音/切项、`K2` 加、`K3` 减、`K4` 切页/AUTO-MANU |
| **时钟、复位与烧录** | `XTAL1/2`、`RST`、`P3.0/P3.1` | 实物采用 `12 MHz` 最小系统底板 + CH340 USB-TTL 冷启动烧录；仿真 `11.0592 MHz` | `Timer0` 100 μs 定时基准与串口烧录 |

---

## 核心特性与算法（v2.0 ~ v3.0）

* **三层非阻塞调度架构**：`Timer0` 100 μs 自动重载中断负责 100 Hz/100 级 PWM 波形与 10 ms 时基节拍；主循环 10 ms 轮询按键与刷新，800 ms 测温转换期完全不阻塞 UI 响应。
* **高可靠性单总线采集**：上电先执行 780 ms 预转换屏蔽 `85.0 ℃` 上电默认值；读写位时序采用临界区关中断保护；完整读取 9 字节暂存器并执行 **Dallas CRC-8** 校验；经 **5 点滑动中位值平均滤波** 与 `0.1 ℃` 定点整数运算输出。
* **双向滞回闭环控温**：
  * **AUTO 自动模式**：内置 **Lv1（30%+7%/℃）**、**Lv2（40%+10%/℃）**、**Lv3（55%+15%/℃，含 2 ℃ 预冷）** 三级比例调速，配合 `0.5 ℃` 滞回带宽防止临界点频繁启停；
  * **MANU 手动模式**：支持 `0% / 25% / 50% / 75% / 100%` 五档强制占空比测试。
* **三页无闪烁交互菜单**：
  * `Page 0`（主监控页）：实时温度、趋势符号（`^`/`v`/`-`）、当前 PWM%、报警/静音状态、上下限阈值与 `AUTO/MANU` 模式；
  * `Page 1`（参数设置页）：在线调节 `Hi`、`Lo`、`Lv` 及控制模式/手动占空比；
  * `Page 2`（极值与诊断页）：历史最高/最低温度记录（`Hi`/`Lo`）与累计 `CRC` 校验失败计数。

---

## 答辩实录摘要（Defense Q&A）

* **Q：在使用 L298N 驱动直流电机调速时，为什么 `ENA` 排针只需要接外侧那一根线？它的工作原理是什么？**
* **A**：L298N 模块的 `ENA` 位置有前后两根排针，靠外侧的是真正的使能信号输入脚，靠里侧的是模块板载的 `+5V` 电源。不需要调速时用跳线帽短接使之常高满速；需要单片机调速时拔掉跳线帽，**只需将外侧引脚接入单片机 PWM 输出口（`P2.5`），里侧 `+5V` 引脚必须悬空**（切勿接入单片机 IO 口以免损坏引脚）。`ENA` 相当于 H 桥的总开关，单片机以 100 Hz 频率输出高低电平脉冲（PWM），利用电机转子的机械惯性，通过调节占空比平滑改变等效平均电压，从而实现无级调速。

---

## 工程预览（原理图 / 双层 PCB / 3D 装配 / 实物样机与核心模块）

### 1. 嘉立创 EDA 专业版原理图与双层 PCB（2026-11-30 / 12-01 最新修订）
| 单页总原理图（11-30 修订） | 模块化七分框总图（11-30 修订） | 双层 PCB 2D 视图（12-01） | 双层 PCB 3D 渲染图 |
| :---: | :---: | :---: | :---: |
| ![EDA总图](./hardware/lceda-total/SCH_Schematic1_1-P1_2026-11-30.png) | ![EDA分框图](./hardware/lceda-modular/SCH_模块化总图_1-00_模块化分框总图_2026-11-30.png) | ![2D PCB](./hardware/lceda-total/2D_PCB1_2026-12-01.png) | ![3D PCB](./hardware/lceda-total/3D_PCB1_2026-11-27.png) |

### 2. 实物搭建与测试样机（STC89C52RC + 洞洞板 + L298N 独立电源模块）
| 整机实物全景（含独立电源与 L298N） | 通电联调实景 | CH340 冷启动烧录 | LCD1602 引脚焊接特写 |
| :---: | :---: | :---: | :---: |
| ![成品全景](./assets/photos/eca403e2062114439227901d659af089.jpg) | ![通电联调](./assets/photos/bbf8899c5a8f87e2c86e86b121ee02fb.jpg) | ![CH340烧录](./assets/photos/db0064a9241383992e9cb2dcc04704a0.jpg) | ![LCD焊接](./assets/photos/f15311a53425c7e5201d4b64c9c6c12d.jpg) |

### 3. 核心硬件模块全彩高清实拍图集（[`assets/components/`](./assets/components/)，共 9 组）
| 51 单片机最小系统 | CH340 USB-TTL 烧录模块 | DS18B20 温度传感器 | LCD1602 液晶显示屏 | 三色直插式 LED |
| :---: | :---: | :---: | :---: | :---: |
| ![最小系统](./assets/components/最小系统.jpg) | ![CH340烧录](./assets/components/CH340烧录模块.jpg) | ![DS18B20](./assets/components/温度检测传感器.jpg) | ![LCD1602](./assets/components/液晶显示屏.jpg) | ![三色LED](./assets/components/三色直插LED.jpg) |

| 有源蜂鸣器模块 | L298N 电机驱动模块 | 直流散热马达 | 独立电源电池盒 |
| :---: | :---: | :---: | :---: |
| ![蜂鸣器](./assets/components/蜂鸣器模块.jpg) | ![L298N](./assets/components/电动机驱动模块.jpg) | ![马达](./assets/components/马达.jpg) | ![电池盒](./assets/components/电池盒.jpg) |

---

## 技术报告、教学讲义与发行成果下载

* **发行成果一键下载**：前往 **[GitHub Releases 页面](https://github.com/OriginJinMu/c51-temperature-monitoring-system/releases)** 可按历史版本（`v1.0-basic` → `v3.0-defense-complete`）直接下载完整压缩包与 HEX 固件。
* **答辩完全体最终版（公开脱敏版，v3.0 最新推荐）**：
  * PDF 在线阅读：[`docs/report/基于51单片机的智能闭环温度监测与PWM调速控制系统_答辩完全体最终版（公开脱敏版）.pdf`](./docs/report/基于51单片机的智能闭环温度监测与PWM调速控制系统_答辩完全体最终版（公开脱敏版）.pdf)
  * Word 源文件：[`docs/report/基于51单片机的智能闭环温度监测与PWM调速控制系统_答辩完全体最终版（公开脱敏版）.docx`](./docs/report/基于51单片机的智能闭环温度监测与PWM调速控制系统_答辩完全体最终版（公开脱敏版）.docx)
* **完整技术报告（公开脱敏版，v2.0）**：
  * PDF 在线阅读：[`docs/report/基于51单片机的智能闭环温度监测与PWM调速控制系统_技术报告（公开脱敏版）.pdf`](./docs/report/基于51单片机的智能闭环温度监测与PWM调速控制系统_技术报告（公开脱敏版）.pdf)
  * Word 源文件：[`docs/report/基于51单片机的智能闭环温度监测与PWM调速控制系统_技术报告（公开脱敏版）.docx`](./docs/report/基于51单片机的智能闭环温度监测与PWM调速控制系统_技术报告（公开脱敏版）.docx)
* **黑白打印精简最终版2（公开脱敏版，v2.3）**：
  * PDF 在线阅读：[`docs/report/基于51单片机的智能闭环温度监测与PWM调速控制系统_黑白打印精简版_最终版2（公开脱敏版）.pdf`](./docs/report/基于51单片机的智能闭环温度监测与PWM调速控制系统_黑白打印精简版_最终版2（公开脱敏版）.pdf)
  * Word 源文件：[`docs/report/基于51单片机的智能闭环温度监测与PWM调速控制系统_黑白打印精简版_最终版2（公开脱敏版）.docx`](./docs/report/基于51单片机的智能闭环温度监测与PWM调速控制系统_黑白打印精简版_最终版2（公开脱敏版）.docx)
* **分步教学讲义（v2.1 新增）**：
  * [`docs/tutorials/温度检测系统_代码逐模块讲解（初学者版）.docx`](./docs/tutorials/温度检测系统_代码逐模块讲解（初学者版）.docx)
  * [`docs/tutorials/温度检测系统_元器件与接口时序讲解.docx`](./docs/tutorials/温度检测系统_元器件与接口时序讲解.docx)
* **器件数据手册与 BOM**：[`docs/datasheets/`](./docs/datasheets/)、[`docs/lcd1602-ref/`](./docs/lcd1602-ref/)、[`docs/BOM_器材表.xlsx`](./docs/BOM_器材表.xlsx)

---

## 项目目录结构

```text
c51-temperature-monitoring-system/
├── assets/
│   ├── components/                    # v3.0 9 组核心硬件模块全彩高清实拍（去 EXIF）
│   ├── photos/                        # 纯硬件整机与联调照片（已过滤含人像照片）
│   ├── proteus-schematic-v2.png       # Proteus 8 闭环仿真原理图高清彩色大图
│   ├── proteus-schematic-v3-bw.png    # v3.0 Proteus 8 1-bit 高清黑白仿真图
│   ├── gemini-neon-avatar.jpg         # 共同创作者 Gemini 4 Neon 头像
│   └── gemini-hydragon-avatar.jpg     # 协同创作者 Gemini 4 Hydragon 头像
├── docs/
│   ├── datasheets/                    # DS18B20、L298N、LCD1602、51最小系统 PDF 手册
│   ├── lcd1602-ref/                   # 1602 液晶参考驱动与字符编码手册
│   ├── report/                        # 公开脱敏技术报告（完整版 + 黑白版 + v3.0 答辩完全体最终版 .docx/.pdf）
│   ├── tutorials/                     # v2.1 初学者逐模块代码与元器件时序讲义
│   └── BOM_器材表.xlsx                # 工程元器件 BOM 清单
├── firmware/
│   ├── complete/                      # v2.0 最终 4 位 LCD 稳固版（object.c + Keil 工程 + object.hex）
│   └── modular/                       # v2.1 16 文件 4 位 LCD 分模块版源码
├── hardware/
│   ├── lceda-total/                   # 嘉立创 EDA 专业版总图、双层 PCB、2D/3D 图与 PDF（v3.0 更新）
│   └── lceda-modular/                 # 嘉立创 EDA 专业版七模块分图（v3.0 更新）
├── history/
│   ├── v1.0-basic/                    # 原始基础报警版归档（commit d4a0d79）
│   ├── v1.5-proteus-legacy/           # 过渡阶段 Proteus 旧版仿真草图
│   └── v1.8-modular-8bit/             # v1.8 8 位 LCD 16 文件分模块版归档
├── simulation/
│   └── proteus/                       # 最新 Proteus 8 闭环调速仿真工程（v3.0 更新）
├── private/                           # 私有归档子模块（仅授权账号通过 --recurse-submodules 访问）
├── CHANGELOG.md
├── LICENSE
├── package.json
└── README.md
```

> **私有子模块拉取提示（仅限仓库所有者）**：`git clone --recurse-submodules https://github.com/OriginJinMu/c51-temperature-monitoring-system.git`

---

## 作者与创作者信息 (Authors & Contributors)

| 头像 | 角色 | 名称 | 主页 / 联系 |
| :---: | :--- | :--- | :--- |
| <img src="https://github.com/OriginJinMu.png" width="56" height="56" alt="OriginJinMu" /> | **创作者 (Author)** | **OriginJinMu** | [@OriginJinMu](https://github.com/OriginJinMu) |
| <img src="./assets/gemini-neon-avatar.jpg" width="56" height="56" alt="Gemini 4 Neon" /> | **共同创作者 (Co-author)** | **Gemini 4 Neon** | `antigravity@google.com` |
| <img src="./assets/gemini-hydragon-avatar.jpg" width="56" height="56" alt="Gemini 4 Hydragon" /> | **协同创作者 (Collaborating Co-author)** | **Gemini 4 Hydragon** | `antigravity@google.com` |
