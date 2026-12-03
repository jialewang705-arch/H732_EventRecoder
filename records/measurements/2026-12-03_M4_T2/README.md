# M4-T2：240 Hz / ±4 g / ±500 dps 配置 + 原始数据 **PASS**（2026-12-03）

## 目标

按 LSM6DSV16X 数据手册冻结量程/ODR，写读回 CTRL1/2/3/6/8，并读取 OUTX 原始值、
做 raw→mg/mdps 换算；不包含自检、DRDY、FIFO。

## 寄存器依据（ST `lsm6dsv16x_reg.h` 2024）

| 寄存器 | 位 | 值 | 含义 |
|---|---|---|---|
| CTRL1_XL 0x10 | odr_xl[3:0] | `0x07` | 240 Hz |
| CTRL2_G 0x11 | odr_g[3:0] | `0x07` | 240 Hz |
| CTRL3_C 0x12 | BDU bit6 + IF_INC bit2 | `0x44` | 块更新 + 地址自增 |
| CTRL6_C 0x15 | fs_g[3:0] | `0x02` | ±500 dps |
| CTRL8_XL 0x17 | fs_xl[1:0] | `0x01` | ±4 g |
| OUT 0x22..0x2D | 12 B | — | gyro XYZ + accel XYZ，小端 |

灵敏度：**±4 g = 0.122 mg/LSB**；**±500 dps = 17.50 mdps/LSB**（ST 官方换算）。
整数换算：`mg = raw*122/1000`，`mdps = raw*175/10`。

## 实测结果（COM5，115200）

```text
BOOT ... fw=0.9.0-rtos-m4t2 boot=0x65020009 ...
IMU rc=0x00 who=0x70 ctrl1=0x00 ctrl2=0x00 ctrl3=0x44 ok=0x01
CFG rc=0x00 who=0x70 c1=0x07 c2=0x07 c3=0x44 c6=0x02 c8=0x01 ok=0x01
DATA rc=0x00 gx=-22 gy=-8 gz=-9 ax=-4943 ay=2610 az=6055
  mdps=-385,-140,-157 mg=-603,318,738
DATA ... gx=-18 gy=-7 gz=-9 ax=-4951 ay=2613 az=6069
  mdps=-315,-122,-157 mg=-604,318,740
DATA ... gx=-22 gy=-9 gz=-10 ax=-4946 ay=2614 az=6056
  mdps=-385,-157,-175 mg=-603,318,738
...
```

- 配置回读：`c1=0x07 c2=0x07 c3=0x44 c6=0x02 c8=0x01`，与目标一致；
- 静置时加速度幅值约 `sqrt(603²+318²+738²) ≈ 1.0 g`，说明量程/换算量级合理；
- 三轴有静态重力分量（模块不是水平放置），`ax≈-0.60 g, ay≈0.32 g, az≈0.74 g`；
- 陀螺静置有小偏置（约 -0.1~-0.4 dps 量级），**未标定**，不能宣称零偏/精度；
- 轴向/符号只记录当前安装方向，**未做已知转动**（T7 做）。

## 单位换算主机测试

新增 `tests/host/test_lsm6dsv16x_units.c`：±4 g/±500 dps 的整数换算 8 项通过；
主机测试总数 **16/16 PASS**。

## 构建/回归

| 项目 | 结果 |
|---|---|
| Keil | **0 error 0 warning**；Code 100,958 / RO 1,474 / RW 56 / ZI 255,300 B |
| 烧录 | **Verify OK** |
| hex SHA256 | `7061A3922241421565E1C44167F6A62A5716881A2959036FB683FC46A848525B` |
| health | 240 Hz |
| UART 帧回归 | 1/1 PASS（960 条，CRC/seq/ts/pattern） |
| 主机测试 | **16/16 PASS** |

## 边界/下一步

- 当前 I2C **100 kHz**；400 kHz 尚未评估（M4 240 Hz 数据量下 100 kHz 足够）；
- 没有 DRDY，读取时刻不代表 240 Hz 严格节拍（T4 做）；
- 未做自检/失败注入（T3）、FIFO（T5）；
- 真实数据还没接入 `sensor_source`/协议 v2（T6）。
