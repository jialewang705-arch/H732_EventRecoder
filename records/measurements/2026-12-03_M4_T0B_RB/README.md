# M4-T0B / RB 预测试：IMU660RB（LSM6DSRTR）I2C + WHO_AM_I（2026-12-03）

## 接线（用户实接）

| RB 模块 | H723 | 连接器 |
|---|---|---|
| VCC | 3V3 | CN8-7 |
| GND | GND | CN8-11/13（用户 SA0 接 CN7-8 GND，也是 GND） |
| SCL/SPC | PB8 | CN7-2（D15） |
| SDA/SDI | PB9 | CN7-4（D14） |
| SA0/SDO | GND | CN7-8（GND）→ 地址 0x6A |
| INT1/INT2 | 未接 | — |

> 只接了 RB；RC 未接。使用短杜邦线。

## 固件

- `0.8.8-rtos-m4t0b`
- 临时命令 `'P'`：PB8/PB9 软件 I2C（开漏 GPIO，100 kHz 级）扫描 + 读 `WHO_AM_I(0x0F)`；
- 代码：`firmware/app/sensor_probe.c/.h`；**只读探测**，不写传感器配置寄存器；
- 正式 M4 驱动仍留 M4-T1（HAL I2C）。

## 实测输出（COM5，115200）

```text
=== M4-T0B RB probe (PB8=SCL, PB9=SDA) ===
ACK 0x6A
scan: ACK count=01
WHO[0F] @0x6A = 0x6B
WHO[0F] @0x6B = read FAIL
=== end probe ===
```

## 结论

- **RB 的供电/接线/总线基本通过**：
  - I2C 扫描只在 **0x6A** 应答，符合 SA0 接 GND；
  - `WHO_AM_I(0x0F)` 读回 **0x6B**，符合 LSM6DSR 系列常见值（最终以数据手册/驱动头文件为准）；
  - 0x6B 地址不响应，符合“SA0 低 → 0x6A”的预期；
- 未测：CTRL 配置、ODR/量程、输出数据、INT1/DRDY、自检、FIFO；
- 因此这是 **T0B-RB 基本探测 PASS**，不是完整 M4 传感器验收。

## 文件

| 文件 | 内容 |
|---|---|
| `rb_probe_output.txt` | 完整 COM5 抓包（含健康行与 probe 段） |
| `flash_probe3.log` | 最终 probe 固件烧录日志（Verify OK） |
| `before_probe_health.txt` | 探测前健康行 |
