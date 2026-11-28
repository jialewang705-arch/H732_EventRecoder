# ADR-0012：M4 单传感器范围与默认接口（提议，待用户确认）

- 状态：**提议（Proposed）**，2026-11-28
- 依据：`docs/MILESTONES.md` M4、`docs/M4_PLAN.md`、
  `references/planning/hardware_bom_review.md`、`docs/PROTOCOL_M1.md`
- 决策者：用户 + 项目记录

## 背景

M3 已完成并 tag `m3`（FreeRTOS + lwIP + 23,088 B 事件帧）。M4 目标是接入
**单传感器真实数据源**，同时不破坏 M1/M2/M3 的窗口/导出路径。现有 NUCLEO-H723ZG
没有板载 IMU；候选扩展板为 **X-NUCLEO-IKS4A1**（含 LSM6DSV16X/LSM6DSO16IS）。
当前尚未确认购买/到货/针脚焊接。

## 提议决策（待确认）

1. M4 只做 **LSM6DSV16X 单 IMU**；第二 IMU LSM6DSO16IS 留 M6；
2. 总线用 **I2C1（PB8/PB9，400 kHz）**；INT1=PE11；不先做 SPI；
3. 默认 **240 Hz、±4 g、±500 dps**（项目规格未强制时；按机械臂场景可改）；
4. **DRDY 采样为 M4 必做**；FIFO 为 stretch；
5. 默认 **synthetic**，UART `'I'`/`'S'` 切换；只有 WHO_AM_I/自检通过才允许 IMU；
6. 真实数据使用**协议 v2**（清除 SYNTHETIC，增加 sensor meta）；v1 synthetic 保留回归；
7. 硬件到货是 M4-T0B 的硬门；未到货只做离线 T0A，不声称实测。

## 后果

- 需要新增 `sensor_source` 抽象和最小 LSM6DSV16X 驱动；M3 网络路径保持不变；
- 协议 v2 需要 host parser/固件同步升级，并保留 v1 兼容测试；
- IKS4A1 采购/针脚/地址必须实测确认，不能从 BOM 研究直接当收货验证；
- 若 IKS4A1 不可得，需要重新评估板型/引脚/驱动（另写 ADR），不能套用 F1/DIL24 旧板。

## 待用户确认

- 采购状态（已买/未买/是否接受价格与等待）；
- 量程/ODR 是否按推荐值；
- 是否接受“DRDY 必做、FIFO stretch”的范围。
