# M4 计划：单传感器真实数据源（LSM6DSV16XTR / IMU660RC）

状态：**规划稿 v2（2026-11-29 硬件更新）**。用户已购买主 IMU **IMU660RC（LSM6DSV16XTR）**
和第二 IMU **IMU660RB（LSM6DSRTR）**；**尚未到货/上板验证**，模块针脚/接口以实物和资料为准。
M4-T0A 可离线开始；T0B 起等模块到货。M3 已 tag `m3`，本计划不修改 M3 已验收路径。

## 实施进度

- [x] **M4-T0A（2026-11-30）**：`sensor_source` 抽象（synthetic 默认、IMU 占位未实现）、
  `test_sensor_source`、`docs/PROTOCOL_V2_DRAFT.md`；构建 0/0、主机 14/14 PASS；
  2026-12-01 补板上回归：烧录 Verify OK、health 240 Hz、UART 帧 1/1；
  适配器接回后 ping 20/20、TCP 1/1；当前 link 100M 半双工（`fd=0`）。
  证据：`records/measurements/2026-11-30_M4_T0A/`。
- [x] **M4-T0B-RB（2026-12-03，仅 RB 基本探测）**：PB8/PB9 软件 I2C 扫描 + WHO_AM_I；
  RB 仅 0x6A 应答、WHO=0x6B（SA0 接 GND）；未做 CTRL/ODR/数据/DRDY；RC 未接。
  证据：`records/measurements/2026-12-03_M4_T0B_RB/`、`records/sessions/2026-12-03_01_m4_t0b_rb.md`。
- [x] **M4-T0B-RC（2026-12-03，PASS）**：RC 正面丝印确认并重新接线后，
  软件 I2C 扫描 **ACK 0x6A**、`WHO_AM_I(0x0F)=0x70`；SA0=GND、CS=3V3；
  仅基本总线/WHO，未做 CTRL/ODR/数据/DRDY/自检。
  证据：`records/measurements/2026-12-03_M4_T0B_RC/`、`records/sessions/2026-12-03_03_m4_t0b_rc_pass.md`。
- [x] **M4-T1（2026-12-03，PASS）**：正式 HAL I2C1 驱动（PB8/PB9，100 kHz timing）；
  `IMU rc=0x00 who=0x70 ctrl3=0x44 ok=0x01`；烧录 Verify OK、health 240 Hz、UART 帧 1/1；
  只做 WHO/复位/BDU+IF_INC/基础读写；ODR/量程/自检/DRDY 留 T2–T4。
  证据：`records/measurements/2026-12-03_M4_T1/`、`records/sessions/2026-12-03_04_m4_t1.md`。
- [x] **M4-T2（2026-12-03，PASS）**：CTRL1/2 ODR=0x07（240 Hz）、CTRL6 FS_G=0x02（±500 dps）、
  CTRL8 FS_XL=0x01（±4 g）、CTRL3=0x44；回读一致；读取 0x22 起 12 B，静置加速度幅值约 1.0 g；
  `raw→mg/mdps` 主机测试通过；未做 DRDY/自检/FIFO；100 kHz 保持。
  证据：`records/measurements/2026-12-03_M4_T2/`、`records/sessions/2026-12-03_05_m4_t2.md`。
- [x] **M4-T3（2026-12-03，PASS）**：正号自测通过（dmg=512/361/251，dmdps=378420/391020/397600，
  阈值 50–1700 mg、150–700 dps）；失败注入三种均检测（错 WHO/NACK/错配置），结束后恢复配置。
  证据：`records/measurements/2026-12-03_M4_T3/`、`records/sessions/2026-12-03_06_m4_t3.md`。
- [x] **M4-T4（2026-12-03，PASS）**：PE11/EXTI11；`INT1_CTRL=0x03`、`CTRL4.drdy_pulsed=1`；
  ISR 只 TIM2 时间戳→队列→任务→256 项诊断环；长测 94.5 s：seq=22,711、rate 240.22 Hz、
  qdrop=0、drain=22,711、min/max 4160/4165 µs。
  未在 ISR 读样本；真实样本→M1 ring 留 T6。
  证据：`records/measurements/2026-12-03_M4_T4/`、`records/sessions/2026-12-03_07_m4_t4.md`。
- [ ] **M4-T5（stretch，未做）**：FIFO watermark/burst/overflow 可解释；或明确 DRDY-only 限制。
- [x] **M4-T6（2026-12-03，PASS）**：真实样本→M1 ring；`'R'/'S'` 切换；
  协议 v2（44 B 头 + 16 B meta + 960×24 B + CRC = 23,104 B）；UART v2 与 **TCP v2**
  均 960 条、CRC/seq/ts/real_imu/meta 通过；v1 合成 UART/TCP 回归 PASS。
  证据：`records/measurements/2026-12-03_M4_T6/`、`records/sessions/2026-12-03_08_m4_t6_uart.md`、
  `records/decisions/ADR-0013_m4_protocol_v2.md`。
- [x] **M4-T7（2026-12-03，PASS，含用户确认取舍）**：静置 5/5；30 min 数据路径
  （31.45 min、453,359 DRDY、published 453,352、0 队列丢/0 读错、240.21 Hz）；
  周期帧采集 15/30（主机侧中断，不声称 30/30）；已知转动 X/Y/Z 轴映射/符号可解释；
  资源 Code 118,862 / ZI 255,392 / heap 7,816 B。
  证据：`records/measurements/2026-12-03_M4_T7/`、`records/acceptance/2026-12-03_M4_acceptance.md`。
- [x] **M4-T8（2026-12-03，已完成）**：release `records/releases/M4_2026-12-03/`；
  tag `m4`；M3 tag 不移动。
- **M4-T5（FIFO）为 stretch，未实现**；不写入验收通过项。

上游依据：`docs/MILESTONES.md` M4（单传感器：WHO_AM_I、自检、DRDY/FIFO、单位/量程）；
`references/planning/project_specs.md` L1；`records/purchases/2026-11-29_m4_imu_modules.md`；
`docs/PROTOCOL_M1.md`（v1 合成帧语义：M4 接真实 IMU 必须清除 SYNTHETIC 并另立版本）。

## 0. 硬件变更（2026-11-29）

| 角色 | 用户购买 | 传感器 | 用途 |
|---|---|---|---|
| 主 IMU | **IMU660RC** | **LSM6DSV16XTR** | M4 唯一真实数据源 |
| 第二 IMU | **IMU660RB** | **LSM6DSRTR** | M6 可选双 IMU（M4 不用） |

- 原 IKS4A1 方案被实际采购替代；不再依赖 Arduino 扩展板/IOREF；
- 模块接口（I2C/SPI）、引脚丝印、供电/上拉/地址、INT 是否引出：**T0B 逐一实测确认**；
- 第二 IMU 不再是 LSM6DSO16IS，M6 的第二路型号/ODR/驱动要按 LSM6DSRTR 重新评估。

## 1. 目标与完成定义（M4 DoD）

1. 在 **IMU660RC / LSM6DSV16XTR** 上完成：总线访问、WHO_AM_I、复位、量程/ODR 配置、
   自检、DRDY 采样；真实数据与 synthetic 严格区分；
2. 240 Hz 单传感器数据进入现有 **M1 环形缓存 → M2 窗口 → M3 UART/TCP 帧**路径；
   不破坏 M1/M2/M3 已验收功能；
3. 真实数据帧使用**协议 v2**（自描述量程/ODR/传感器），主机可解析并显示单位；
4. 基本完整性：序号连续、时间戳单调、DRDY/丢样/溢出可观测；能说明“检测不到哪些丢样”；
5. 证据：接线/模块照、WHO_AM_I/寄存器原始值、自检结果、静态/已知转动数据、主机日志、
   map/资源；**没有实测就不写通过**。

## 2. 范围 / 非范围

**做**：主 IMU（LSM6DSV16XTR）、I2C（若模块支持；否则 T0B 另定 SPI）、INT/DRDY、
自检、量程/ODR、序列/时间戳、真实数据接入/协议 v2、主机解析、M3 回归。

**不做（留给 M6/后续）**：第二 IMU LSM6DSRTR、双 IMU 时间映射、传感器融合、
ROS/ROS2 接口、环境传感器（磁/压/温）、低功耗、OTA、Linux 主机端、8 设备压力测试。

## 3. 硬件前提与接线（到货后逐项核）

- 主模块：**IMU660RC（LSM6DSV16XTR）**；第二模块：**IMU660RB（LSM6DSRTR）** 留 M6；
- 采购链接（用户提供，本环境未打开核验）：
  - 主：<https://item.taobao.com/item.htm?id=1050166738257&skuId=6134036457943>
  - 第二：<https://item.taobao.com/item.htm?id=898827999398&skuId=6134031433034>
- 模块到货先看 **丝印/引脚定义/接口选择**；不要假设它和 IKS4A1 针脚相同：
  - 若模块支持 I2C：候选 SCL=PB8、SDA=PB9（I2C1，400 kHz），地址 0x6A/0x6B 待扫描；
  - 若只有 SPI：另选 H723 空闲 SPI 引脚并写 ADR，不能套用 ETH/其它板卡引脚；
  - INT/DRDY：候选 PE11/EXTI11；若模块未引出 INT，则 DRDY 方案需改（轮询/定时器），A4 边界要写清；
  - 3.3 V 供电、共地，不接 5 V；检查模块板上 LDO/电平转换/上拉/地址跳线；
- 线材：短 2.54 mm 公对母杜邦线（3V3/GND/SCL/SDA/INT 至少 5–6 根）；排针是否已焊以实物为准；
- 检查点：3.3 V 对 GND 电阻/上电电压、总线空闲电平、地址扫描、INT 空闲电平；
  拍模块正反面/丝印/线序照；记录模块 revision；
- 未到货前只做 T0A 离线部分；不得用“计划值”冒充实测。

## 4. 架构

```text
TIM6 240Hz (synthetic fallback) ─┐
                                 ├─> sensor_source_read() ─> task_acq ─> ring buffer
LSM6DSV16XTR DRDY/INT ─> queue ──┘        (M1/M2 既有窗口/帧路径)
                                                 │
                                                 v
                                    M2 window / M3 UART/TCP export
```

- **source 抽象**：`sensor_source` 统一提供 `{ts_us, sample_seq, ax..gz, quality}`；
  synthetic 源保留（M1/M2 回归），IMU 源是新增实现；默认 **synthetic**，不因传感器缺席而启动失败。
- **驱动**：`firmware/sensors/lsm6dsv16x.c/.h`，最小寄存器级总线访问；WHO_AM_I/复位/
  ODR/FS/BDU/自检/DRDY 配置；接口（I2C/SPI）在 T0B 按模块确定后固定。
- **中断**：DRDY → EXTI（候选 EXTI11/PE11）→ 只取 TIM2 64-bit 时间戳并投递队列
  （不在 ISR 里读总线）；EXTI 优先级数值 ≥5，建议 6。
- **任务**：采集任务从 source 取样本/时间戳；队列深度/溢出计数进 health；不阻塞窗口/导出。
- **FIFO（stretch）**：DRDY 单样本路径先通过；FIFO watermark/burst 作为增强，
  需记录溢出/丢样，不能把 FIFO 溢出静默当 0。
- **源选择**：UART 命令 `'I'`/`'S'`（或编译开关）切换 IMU/synthetic；只有 IMU
  init+WHO_AM_I 成功后允许切；health 显示 `src=`。

### 协议 v2（候选，M4-T2 冻结）

v1 帧为 44 B 头 + N×24 B + CRC，flags 的 SYNTHETIC 位在 M1/M2/M3 恒置 1；
`docs/PROTOCOL_M1.md` 已明确“真实 IMU 后清除该位并另立协议版本”。

M4 候选 v2：

- `version=0x02`，仍为 EVENT_WINDOW；**清除 SYNTHETIC**；
- 增加 16 B `sensor_meta`（放在 44 B 头之后、样本之前）：
  `sensor_id(u16)`、`acc_fs_g_x100(u16)`、`gyro_fs_dps(u16)`、`odr_hz(u16)`、
  `flags2(u16)`、`fifo_watermark(u16)`、`reserved(u32)`；
- 样本仍 24 B/条（原始 int16 + ts + seq），主机按 meta 换算 mg/dps；
- v1 合成帧继续由 host parser 支持（回归）；v2 解析器单独路径；
- 最终字段/字节序/兼容策略在 **ADR-0013** 记录后再实现，不在计划阶段假装已定。

## 5. 任务分解

| ID | 任务 | 产出 | 验证 | 预估 |
|---|---|---|---|---|
| M4-T0A | 离线：计划/ADR/协议 v2 草案、硬件采购清单、source 抽象设计；可选：source 抽象空实现保持 synthetic 不变 | 文档、构建仍 0/0、M3 回归 | 无硬件可做 | 2 h |
| M4-T0B | 到货/上板：模块型号/丝印、接口（I2C/SPI）、供电、GND、INT/DRDY、地址扫描 | 照片、电压/扫描日志 | 人工检查 + 串口 | 1–2 h |
| M4-T1 | I2C/WHO_AM_I/复位/超时定位 | 驱动最小可读、错误码 | 读回 WHO_AM_I 与手册一致 | 3 h |
| M4-T2 | 量程/ODR 配置（240 Hz、±4 g、±500 dps 候选）、单位换算 | 寄存器配置/回读、静态 raw 数据 | 万用表/静置/手册换算 | 3 h |
| M4-T3 | 自检 + 失败注入（错 WHO/错配置/断线） | 自检报告/失败日志 | 按数据手册流程，失败可解释 | 3 h |
| M4-T4 | DRDY EXTI/时间戳/seq/ring 接入；60 s 速率/连续性 | 真实源 240 Hz 数据、计数 | 连续 60 s 序号无缺口；时间戳单调 | 3 h |
| M4-T5 | FIFO（stretch）或明确 DRDY-only 限制 | FIFO 配置/溢出计数 | 水印/溢出可解释 | 3 h |
| M4-T6 | 真实源接入 + 协议 v2 + UART/TCP + 主机解析；M3 回归 | 真实帧、v2 parser、回归报告 | CRC/seq/ts；TCP/UART 路径不变 | 3 h |
| M4-T7 | 验收：静态/已知转动、数据质量、30 min 连续、资源/map | 验收报告/原始数据 | A1–A8 | 3 h |
| M4-T8 | 归档/README/tag `m4`（如通过） | release | 可复现 | 2 h |

合计约 **22–24 h**（15 h/周，约 1.5–2 周），不含等板时间。硬件到货是 T0B 的硬门。

## 6. 验收标准（目标，实测另填）

| # | 测试 | 方法 | 合格条件 |
|---|---|---|---|
| M4-A1 | 硬件/总线 | 目检、电压、I2C 扫描、WHO_AM_I | 板/接线正确；WHO_AM_I 与手册一致；无总线卡死 |
| M4-A2 | 配置/单位 | 240 Hz、±4 g、±500 dps；静态读数 | 回读一致；raw→mg/dps 换算/端序正确；无明显错帧 |
| M4-A3 | 自检 | 数据手册 self-test；错 WHO/断线注入 | 自检结果可解释；失败能被检测，不静默通过 |
| M4-A4 | DRDY/完整性 | 60 s 连续、序号/时间戳/中断计数 | seq 连续（或缺口有计数）、ts 单调、速率约 240 Hz |
| M4-A5 | FIFO（选做） | watermark/burst/overflow | 溢出可检测；未做则明确 DRDY-only 边界 |
| M4-A6 | 集成/回归 | 真实帧 v2 经 UART/TCP；M3 A2/A3/A4/A5 回归 | 960 样本/帧、CRC/seq/ts 通过；网络/慢消费者不回归 |
| M4-A7 | 数据质量 | 静置/已知方向/慢转；原始日志 | 轴向/符号/单位可解释；不宣称已标定/高精度 |
| M4-A8 | 资源/可观测 | map/health/日志 | Flash/RAM 在预算；source/WHO/ODR/DRDY/FIFO/溢出计数可读 |

## 7. 资源预算（待实测）

| 项 | 估计 | 说明 |
|---|---|---|
| 驱动 + source | ~3–6 KB Flash | 以 map 为准 |
| 队列/样本缓冲 | <2 KB | DRDY 队列 16–32 条 |
| I2C 负载 | ~5 KB/s @240 Hz | 12–20 B/样本 + 状态；400 kHz 足够，实测抖动 |
| M3 现状 | Code 84,390 / RW 56 / ZI 255,212 B | M4 不得破坏分区/网络缓冲 |

## 8. 风险与对策

| 风险 | 影响 | 对策 |
|---|---|---|
| 模块到货/针脚未焊/接口不符 | M4 无法开始硬件 | T0A 先做；到货先读丝印/资料；必要时补排针/换接线，不裸焊芯片 |
| 接线错/5V/短路 | 损坏板/传感器 | 断电接线、万用表核 3.3V/GND/IOREF、限流电源、逐根核 |
| I2C 地址/WHO_AM_I 记错 | 读不到 | 手册 + 扫描 + 原始读回；8 位/7 位地址分开记录 |
| EXTI 优先级/冲突 | 丢 DRDY/系统卡 | 优先级 ≥5 约束、单中断源先通、计数验证 |
| 240 Hz 阻塞 I2C | 采样抖动/丢样 | 400 kHz、只读必要寄存器、后续 FIFO/优化 |
| 真实/合成混淆 | 诚信/验收错误 | flags 必须清 SYNTHETIC；真实数据单独标记；计划值不当实测 |
| 协议 v2 改坏 M3 | 回归 | v1 路径保留，v2 走独立版本；M3 A2/A3/A4/A5 回归 |
| 自检流程理解错 | 假通过 | 按手册/ST 官方流程；错配置/断线注入作对照 |

## 9. 需要你确认的默认选择

1. **硬件已购**：主 **IMU660RC / LSM6DSV16XTR**、第二 **IMU660RB / LSM6DSRTR**；到货前不做 T0B；
2. **范围**：M4 只做主 IMU，第二 IMU 留 M6（其型号已变为 **LSM6DSRTR**，M6 需重新评估）；
3. **总线**：模块若支持 I2C，用 I2C1（PB8/PB9，400 kHz）+ INT（候选 PE11）；若只有 SPI，T0B 另定并写 ADR；
4. **量程/ODR**：240 Hz、±4 g、±500 dps（项目规格未指定时推荐；可按机械臂场景改）；
5. **DRDY vs FIFO**：DRDY 为必做门槛，FIFO 作为 stretch；
6. **源选择**：默认 synthetic；UART `'I'` 切 IMU，`'S'` 切回（只有 WHO/自检通过才允许切）；
7. **协议**：真实数据用 v2（带 sensor_meta），v1 synthetic 保留回归。

## 10. 时间安排（15 h/周）

- 第 1 周：T0A 离线（source 抽象/协议草案/采购确认）；板到后 T0B–T1；
- 第 2 周：T2–T4（配置/自检/DRDY）；
- 第 3 周前段：T5–T7（FIFO/集成/验收）；T8 归档/tag（若通过）。
- 若板未到：只做 T0A，不把 T1+ 标为进行中。

## 11. 记录要求

- 每阶段 `records/measurements/YYYY-MM-DD_M4_T*/` 保存原始串口/寄存器/I2C 日志、照片、引脚；
- 计划值/实测值分开；synthetic 与 real 的 flags/来源必须可追溯；
- 失败/超时/总线错误写 session，不补造；
- 重要取舍（协议 v2、总线、量程、FIFO）写 ADR；
- 通过后 release `records/releases/M4_<date>/`，annotated tag `m4`（不移动 `m3`）。
