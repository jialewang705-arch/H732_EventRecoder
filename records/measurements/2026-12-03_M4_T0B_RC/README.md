# M4-T0B-RC：IMU660RC（LSM6DSV16XTR）I2C + WHO_AM_I **PASS**（2026-12-03）

## 最终接线

模块正面引脚（从左到右/按丝印）：`VCC, GND, SCL/SPC, SDA/SDI, SA0/SDO, CS, INT1, INT2`。

| RC 模块 | H723 | 连接器 |
|---|---|---|
| VCC | 3V3 | CN8-7 |
| GND | GND | CN8-11/13 |
| SCL/SPC | PB8 | CN7-2（D15） |
| SDA/SDI | PB9 | CN7-4（D14） |
| SA0/SDO | GND | CN8-11/13（地址 0x6A） |
| CS | 3V3 | CN8-7（I2C 模式必须高） |
| INT1/INT2 | 未接 | — |

## 实测输出

固件 `0.8.8-rtos-m4t0b`，命令 `'P'`（PB8/PB9 软件 I2C）：

```text
=== M4-T0B RB probe (PB8=SCL, PB9=SDA) ===
bus idle: SCL=0x01 SDA=0x01
ACK 0x6A
scan: ACK count=01
WHO[0F] @0x6A = 0x70
WHO[0F] @0x6B = read FAIL
=== end probe ===
```

- 只有 **0x6A** ACK，符合 SA0=GND；
- `WHO_AM_I(0x0F)=0x70`，与 LSM6DSV16X 常见值一致（正式驱动再按手册复核）；
- 0x6B 不应答，符合 SA0 低；
- 板子 health 仍 **240 Hz**。

## 结论

- **T0B-RC：PASS（基本总线/WHO_AM_I）**；
- 之前 no ACK 是 RC 侧接线/CS 引脚位置未接对；正面丝印核对并重新接线后通过；
- **尚未做**：CTRL 配置、ODR/量程、输出数据、INT1/DRDY、自检、FIFO、正式驱动；
- 下一步 M4-T1：用 HAL I2C 写正式 LSM6DSV16X 驱动；`sensor_probe` 只保留诊断，不作产品路径。

## 文件

| 文件 | 内容 |
|---|---|
| `rc_probe_output_reconnected.txt` | 重新接线后的完整 probe 抓包（PASS） |
| `rc_probe_output.txt` | 第一次失败（no ACK） |
| `rc_probe_output_cs_high.txt` / `...2.txt` | CS 接 3.3V 仍失败的历史 |
| `flash_cs_high.log` | 带空闲电平诊断的 probe 烧录日志 |
| `health_after_rc.txt` | 探测后 health（240 Hz） |
