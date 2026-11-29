# 会话记录：2026-11-29_01 — M4 硬件采购（IMU660RC/RB）

## 用户提供

| 角色 | 模块 | 传感器 | 链接 |
|---|---|---|---|
| 主 IMU | IMU660RC | **LSM6DSV16XTR** | Taobao id=1050166738257 / sku=6134036457943 |
| 第二 IMU | IMU660RB | **LSM6DSRTR** | Taobao id=898827999398 / sku=6134031433034 |

- 已购买；**未到货/未上板/未验证**；
- 本环境未打开淘宝页面（不核验价格/库存/资料）。

## 影响

1. **M4 主传感器仍是 LSM6DSV16X**（TR 为卷带型号），M4 目标/验收不变；
2. 不再使用 IKS4A1/Arduino 扩展板；改为模块 + 杜邦线，I2C/SPI/INT/地址以实物为准；
3. 原计划第二 IMU LSM6DSO16IS → 实际 **LSM6DSRTR**，**M6 需重新评估**（M4 不用）；
4. M4 计划更新为 v2：硬件/接线/T0B 任务按模块改写；
5. ADR-0012 从 Proposed 改为 **Accepted（硬件/单 IMU 范围）**；
   I2C/SPI、量程/ODR 等默认值仍待 T0B/T2 实测冻结。

## 下一步

- **到货前**：M4-T0A（source 抽象/协议 v2 草案），不改 M3 行为；
- **到货后**：先 T0B——看丝印/接口/供电/上拉/地址/INT，拍照片；再 T1 WHO_AM_I；
- 仍可能需要短杜邦线（3V3/GND/SCL/SDA/INT）与排针检查；未确认前不假设模块引脚。

## 证据

`records/purchases/2026-11-29_m4_imu_modules.md`、`docs/M4_PLAN.md`、
`records/decisions/ADR-0012_m4_sensor_scope.md`。
