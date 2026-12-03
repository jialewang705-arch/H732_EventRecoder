# M4-T0B-RC 尝试：IMU660RC（LSM6DSV16XTR）无 ACK（2026-12-03）

## 接线（用户报告）

- RC：VCC/GND/SCL(PB8/CN7-2)/SDA(PB9/CN7-4)，SA0=GND（CN7-8）；
- INT1/INT2 未接；RB 已拆下（按建议）。

## 固件/探测

- `0.8.8-rtos-m4t0b`，命令 `'P'`（PB8/PB9 软件 I2C，扫描 + WHO_AM_I）；
- 同一套线/固件在 RB 上已验证过（RB: ACK 0x6A, WHO=0x6B）。

## 实测结果

```text
=== M4-T0B RB probe (PB8=SCL, PB9=SDA) ===
scan: no ACK (check 3V3/GND/SCL/SDA/SA0/pull-ups)
WHO[0F] @0x6A = read FAIL
WHO[0F] @0x6B = read FAIL
=== end probe ===
```

- **没有任何地址 ACK**，0x6A/0x6B 都读失败；
- 板子仍正常启动/240 Hz，说明 MCU/固件/总线引脚本身没坏（同套路径 RB 已通过）；
- 因此问题在 **RC 模块侧或接线**，不是本次固件改动。

## 优先排查（按可能性）

1. **CS 引脚**：LSM6DSV16X 在 I2C 模式下 **CS 必须为高**。如果 RC 模块把 CS 引出但悬空，
   I2C 不会应答；需要把 CS 接 3V3（若模块没有 CS 引脚，通常板上已拉高，需看丝印/原理图）。
2. **模块 VCC/GND**：量 RC 的 VCC 对 GND 是否 3.3V；是否共地；是否插反/松动。
3. **SCL/SDA 是否接反**：PB8→SCL/SPC，PB9→SDA/SDI；RC 模块丝印可能和 RB 不完全一致。
4. **上拉**：断电量 SCL/SDA 对 3V3 的电阻；上电量空闲电平是否约 3.3V；若为 0，缺上拉/短路。
5. **SA0**：先 GND（0x6A）；无 ACK 时也可试 3V3（0x6B），但全地址无 ACK 通常不是地址问题。
6. **模块是否 I2C 版本/针脚定义与 RB 相同**：需照片/引脚图核对，不能假设。

## 2026-12-03 二次尝试：CS 接 3.3V 后仍 no ACK

用户把 RC 的 CS 接到 3.3V 后再次探测：

```text
=== M4-T0B RB probe (PB8=SCL, PB9=SDA) ===
scan: no ACK (check 3V3/GND/SCL/SDA/SA0/pull-ups)
WHO[0F] @0x6A = read FAIL
WHO[0F] @0x6B = read FAIL
=== end probe ===
```

- CS 高只是 I2C 模式必要条件之一，**仍无 ACK 说明还有别的问题**；
- RB 同路径通过过，优先查：
  1. RC 模块 VCC 是否真的 3.3V（不是只接了线）；
  2. SCL/SDA 空闲电平是否约 3.3V（无上拉/短路会为 0）；
  3. SCL/SDA 是否接反（PB8→SCL，PB9→SDA）；
  4. CS 引脚在模块端是否真的到 3.3V（线/焊点）；
  5. RC 模块是否还有 I2C/SPI 选择跳线/焊桥；
  6. 模块排针是否焊好/插紧。
- 未做任何 RC 的 WHO/数据结论。

## 2026-12-03 三次尝试：CS=3.3V + 增加总线空闲电平

给 probe 增加空闲电平打印后重新烧录（Verify OK）并执行：

```text
=== M4-T0B RB probe (PB8=SCL, PB9=SDA) ===
bus idle: SCL=0x01 SDA=0x01
scan: no ACK
WHO[0F] @0x6A = read FAIL
WHO[0F] @0x6B = read FAIL
=== end probe ===
```

- 空闲 SCL/SDA 都是高（0x01）；但这只能说明 MCU 侧/线没有被拉死，
  **不能证明 RC 模块已供电/上拉正常**（MCU 内部弱上拉也会使线为高）；
- CS 已接 3.3V，仍然全地址 no ACK；
- 下一步必须量模块端：VCC-GND、CS 对 GND、SCL/SDA 对 GND；并核对 SCL/SDA 是否接反。

## 当前结论

- **T0B-RC：未通过（NO ACK）**；
- 不是“RC 坏”或“固件坏”的结论，需按上面检查硬件/CS/供电/上拉；
- 在解决前不写 RC 的 WHO/数据结论。

## 文件

| 文件 | 内容 |
|---|---|
| `rc_probe_output.txt` | 完整 COM5 抓包（含 BOOT/probe） |
|  |  |
