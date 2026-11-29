# ADR-0012：M4 单传感器范围与默认接口（硬件已购修订）

- 状态：**Accepted（硬件载体/单 IMU 范围已确认；总线/量程默认值待 T0B 实测后冻结）**
- 日期：2026-11-28 提议；**2026-11-29 按实际采购修订**
- 依据：`docs/MILESTONES.md` M4、`docs/M4_PLAN.md`、
  `records/purchases/2026-11-29_m4_imu_modules.md`、`docs/PROTOCOL_M1.md`
- 决策者：用户 + 项目记录

## 背景

M3 已完成并 tag `m3`（FreeRTOS + lwIP + 23,088 B 事件帧）。M4 目标是接入
**单传感器真实数据源**，同时不破坏 M1/M2/M3 的窗口/导出路径。
原计划候选是 IKS4A1；**用户已实际购买**：

| 角色 | 模块 | 传感器 | 用途 |
|---|---|---|---|
| 主 IMU | **IMU660RC** | **LSM6DSV16XTR** | M4 唯一真实数据源 |
| 第二 IMU | **IMU660RB** | **LSM6DSRTR** | M6 可选双 IMU；M4 不用 |

模块**尚未到货/未上板验证**；接口（I2C/SPI）、针脚、供电、上拉/地址、INT 是否引出需 T0B 实测。

## 决策

1. M4 只做 **主 IMU LSM6DSV16XTR（IMU660RC）**；第二 IMU **LSM6DSRTR（IMU660RB）** 留 M6；
2. 总线：**若模块支持 I2C**，用 I2C1（SCL=PB8、SDA=PB9，400 kHz），INT/DRDY 候选 PE11/EXTI11；
   若模块只有 SPI，T0B 另选空闲 SPI 并补 ADR，不套用其它板卡引脚；
3. 默认 **240 Hz、±4 g、±500 dps**（项目规格未强制时；按机械臂场景可改，T2 回读确认）；
4. **DRDY 采样为 M4 必做**；FIFO 为 stretch；
5. 默认 **synthetic**，UART `'I'`/`'S'` 切换；只有 WHO_AM_I/自检通过才允许 IMU；
6. 真实数据使用**协议 v2**（清除 SYNTHETIC，增加 sensor meta）；v1 synthetic 保留回归；
7. 硬件到货是 M4-T0B 的硬门；未到货只做离线 T0A，不声称实测。

## 后果

- 新增 `sensor_source` 抽象和最小 LSM6DSV16X 驱动；M3 网络路径保持不变；
- 协议 v2 需 host parser/固件同步升级，并保留 v1 兼容测试；
- 模块接口/地址/INT/上拉必须在 T0B 实测；不能把淘宝描述/计划值当收货验证；
- **M6 影响**：第二 IMU 已从 LSM6DSO16IS 变为 **LSM6DSRTR**，M6 的双 IMU 驱动/ODR/时间映射
  需按 LSM6DSRTR 重新评估；M4 不受影响；
- 不再需要 IKS4A1；若模块无法满足 DRDY/I2C，需重新评估接线/模块（另写 ADR）。

## 冻结条件

- T0B 实测模块接口/针脚/地址/INT 后，把“候选接线/总线”冻结进计划；
- T1 WHO_AM_I 通过后，冻结传感器 ID/地址；T2 配置回读后冻结量程/ODR；
- 若模块与预期不符，ADR 需更新后再继续。
