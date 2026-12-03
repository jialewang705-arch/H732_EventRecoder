# M4-T1：正式 HAL I2C 驱动（LSM6DSV16X）**PASS**（2026-12-03）

## 目标

把 T0B 的 bit-bang probe 替换为正式 **HAL I2C1** 驱动：WHO_AM_I、软复位、基础寄存器读写；
不包含 ODR/量程最终冻结、自检、DRDY、FIFO（T2–T4）。

## 实现

- `firmware/bsp/i2c1.c/.h`：
  - PB8=SCL / PB9=SDA，AF4，开漏，内部弱上拉；
  - I2C1 内核时钟 D2PCLK1（48 MHz），timing `0xF0420E0E`（100 kHz 起步）；
  - `HAL_I2C_MspInit` + `i2c1_init()`；
- `firmware/sensors/lsm6dsv16x.c/.h`：
  - 7-bit 地址 0x6A（SA0=GND），HAL 8-bit 0xD4；
  - WHO_AM_I(0x0F) 期望 0x70；软复位 CTRL3_C.SW_RESET；
  - BDU + IF_INC 配置并回读；读 CTRL1_XL/CTRL2_G/CTRL3_C；
  - `lsm6dsv16x_probe(info)` 返回 rc/who/ctrl1/ctrl2/ctrl3/ok；
- `task_cmd` 新增 `'I'` 命令：运行正式 HAL 探测并打印；
- `tools/keil_sources.json` 新增 `M4/Sensors`；**修复 sync 脚本只清理 M1–M3 导致 M4 组重复**；
- 固件 `0.8.9-rtos-m4t1`。

## 实测结果

```text
BOOT H723_EventRecorder M2 fw=0.8.9-rtos-m4t1 boot=0x65020005 ...
IMU rc=0x00 who=0x70 ctrl1=0x00 ctrl2=0x00 ctrl3=0x44 ok=0x01
```

- I2C1 初始化成功，WHO=0x70；
- 复位后 BDU/IF_INC 写入并回读 = 0x44；
- CTRL1_XL/CTRL2_G 默认 0x00（尚未配置 ODR/量程，T2 做）；
- health 仍 **240 Hz**；
- UART 帧 1/1 PASS（960 条，CRC/seq/ts/pattern）；
- 主机 14/14 PASS。

## 构建/烧录

| 项目 | 结果 |
|---|---|
| Keil | **0 error 0 warning**；Code 90,822 / RO 1,466 / RW 56 / ZI 255,300 B |
| 烧录 | Erase / Programming / **Verify OK** |
| hex SHA256 | `45A872CCCD6A66675ED08CA27922F7A023537D8A1B2FDB5131961DE23B399EA4` |

## 边界

- 当前 I2C **100 kHz**；400 kHz 在 T2 验证后再切；
- 未配置 ODR/量程，未读加速度/角速度，未做自检/DRDY/FIFO；
- `'P'` bit-bang 仍保留为诊断；正式路径用 `'I'`/驱动。

## 下一步 T2

1. 按 LSM6DSV16X 数据手册冻结 ODR=240 Hz、±4 g、±500 dps 的寄存器位；
2. 写入并回读 CTRL1_XL/CTRL2_G/CTRL3_C；
3. 读取 OUTX 原始值，验证单位/端序/静置数据；
4. 再评估 400 kHz。
