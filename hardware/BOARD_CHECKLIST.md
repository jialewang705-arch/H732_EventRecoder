# 板卡与连接核验

## 2026-11-24 实测（用户已连接，旧固件确认不需要保留）

| 项目 | 实测值 | 备注 |
|---|---|---|
| 调试器 | STLINK-V3，`USB\VID_0483&PID_374F` | 序列号 `000400264D46500920373033` |
| ST-LINK 固件 | `V3J17M10B6S1`（2025-10-17 构建） | **未升级**，S:1 属性已记录 |
| 虚拟串口 | `COM5`，`USB\VID_0483&PID_374F&MI_02` | 115200 8N1 已验证 |
| 板载存储 | `E:`（STLINK-V3，仅 DETAILS.TXT） | 无 mbed 盘符 |
| 烧录 | `Erase Done. Programming Done. Verify OK.` | 日志 `records/build/2026-11-24_flash_attempt1.log` |
| 串口输出 | `BOOT H723_EventRecorder M0 fw=0.1.0`、递增 `tick=` | `records/measurements/2026-11-24_M0_serial/` |
| 断点 | 停在 `main` 0x080033e8（SWD，pyocd 验证） | Keil GUI 仍待用户确认 |
| LD1(PB0) 电平 | 寄存器采样出现 0/1 翻转 | 肉眼看灯待用户确认 |
| **产品贴纸** | `NUCLEO-H723ZG` / `NUH723ZG$AT2` | 照片：`hardware/photos/2026-11-24_NUCLEO-H723ZG_top_view.jpg` |
| **PCB 修订（丝印）** | **`MB1364E`** | UM2407 §10.3 对应 `MB1364-H723ZG-E01`；本地原理图 `H723_MB1364_E01.pdf` |
| MCU 封装 | LQFP144（板中央） | 与工程器件 `STM32H723ZGTx` 一致 |
| ST-LINK 指示灯 | LD5 绿色常亮；LD4 红色（COM 默认色，正常） | UM2407 §7.6.1 |
| 照片查验记录 | 见 `hardware/photos/2026-11-24_photo_verification.md` | 原图 SHA256 `EEC75831…76F5` |
| **B1 USER 按键** | 接 **PC13，高电平有效**（SB51 ON，SB58 DNF；R64 100k 下拉、R74 330R、C68 100nF） | 原理图 `H723_MB1364_E01.pdf` page 3；2026-11-25 诊断见 `records/measurements/2026-11-25_B1_button_diag/`，ISSUE-0006 已关闭 |

仍待确认：**Keil GUI 断点**（用户在 Keil 里 Ctrl+F5 停 `main`）。
照片里看不清的部分：贴纸序列号行、跳帽逐脚位置（IDD 跳帽在位；板子在 3V3/USB 供电下工作正常）、
上方红/黑线缆是否接外部电源。

---

## 上电前检查（2026-11-24 已实际执行）

目的：确认板子能供电、ST-LINK 部分工作、电脑能识别调试器与虚拟串口。
**上电本身不会改板上的旧固件**；只有执行下载/烧录才会覆盖。

### 1. 上电前（板子断电，USB 不插）
- [ ] 板子正反面拍照（含丝印型号与 PCB 修订，如 MB1364 Rev.C），存 `hardware/photos/`。
- [ ] 确认只用 **CN1（ST-LINK USB，Micro-B）**；不要接 CN13（USB OTG）。
- [ ] 跳帽按 UM2407 默认：**JP2 = [1-2]（STLINK 供电）**、**JP5 = 3V3**、**JP4（IDD）= ON**。
- [ ] 不接外部电源、不接扩展板、不接杜邦线到任何外设（先把变量降到最少）。
- [ ] 确认 ST-LINK 那半块板子（U7/CN1 区域）没有明显断焊/损坏。

### 2. 上电（插 CN1 USB 数据线到电脑）
- [ ] 用**能传数据**的线（不是纯充电线）；换过线就记下哪根可用。
- [ ] 期望：**LD5（PWR，绿色）常亮**；LD4（COM）在枚举前后有红/绿闪烁。
- [ ] 若 LD5 不亮：先怀疑线/口/供电（换 USB 口、换线、换电脑试），不要先升级固件或改跳帽。
- [ ] 若 LD6（红色过流）亮：立即拔掉，检查短路/扩展板，不要继续供电。

### 3. 电脑侧记录（把结果告诉我，或自己填进本次 session）
- [ ] 设备管理器 → 通用串行总线设备/端口：记录出现的设备全名（应含 STM32 STLink / STLink Virtual COM Port）。
- [ ] 记录**真实 VCP 的 COM 号**（不是蓝牙 COM3/COM4）。
- [ ] 记录调试器识别情况（设备管理器是否报黄叹号、驱动版本）。
- [ ] 原始截图/文本存 `records/measurements/` 或 `records/environment/`，并在 session 记录里引用。
- [ ] 若 Windows 报告未知设备：先记录设备实例 ID，不装来历不明的驱动。

### 4. 此时**不要**做的事
- 不要点 Keil 的 Download/Flash、不要整片擦除、不要改 Option Bytes。
- 不要升级 ST-LINK 固件（除非明确判断必须且用户同意）。
- 不要在没确认旧固件是否保留前烧录本项目固件。

### 5. 上电通过后、烧录前
- [ ] 回答：**板上原有程序是否需要保留？** 需要 → 先用 ST-LINK 工具读回备份；不需要 → 才可下载。
- [ ] 首次下载前检查 `Options for Target → Debug → ST-Link Debugger → Settings`：
      确认连到实际 ST-LINK（工程里带模板序列号 `5BA02477`，见 `docs/BUILD.md` §6）。
- [ ] 下载后按 `records/issues/ISSUE-0002_board_not_connected.md` 的验收清单继续。

---

## 长期记录项（接板后逐次补齐）

记录下列信息到 `records/sessions` 和 `hardware/photos`：
- 板正反面型号/PCB 修订、ST-LINK 部分是否完整、旧项目固件保留需求。
- 数据线型号与 ST-LINK USB 端口；区分板上 OTG USB。
- 供电和跳帽按当前板修订与 UM2407 检查；先 3.3V 逻辑，不混接外部 5V 或多路供电。
- 设备管理器中的调试器及 VCP 名称；COM3/COM4 是蓝牙端口，不是板子。
- 基础 LED/按钮/串口引脚用手册与实际 CubeMX 板定义核对，未连板不填写“实测通过”。

后续 IKS4A1 接线详见 `references/planning/hardware_bom_review.md`：
D14/D15 I²C 方案可避免为 A4/A5 改焊桥；H723 Zio 已有母座可接公针。Morpho 可能未装，不能把空焊孔当排针。
本轮不需要购买扩展板即可推进 M0–M3（M3 需网线/电脑网口）。
测量波形时记录探头接地与信号点；仅在确认不短路时连接仪器。
