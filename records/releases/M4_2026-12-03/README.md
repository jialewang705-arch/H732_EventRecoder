# M4 Release：单传感器真实数据源（2026-12-03）

- 固件：**0.9.3-rtos-m4t6**
- hex SHA256：`3074A4550B31D59C9C69A2E50DE017024C057BF1ED7F568A0CF0BD051B95E59C`
- 验收：**PASS**（A1–A8；A5 FIFO 为 stretch/N/A，用户确认 30 min 长稳取舍）
- 目标：IMU660RC / LSM6DSV16XTR，I2C1 PB8/PB9，INT1→PE11，240 Hz/±4 g/±500 dps，
  真实数据→M1 ring→M2 窗口→M3 UART/TCP，协议 v2。

## 文件

| 文件 | 说明 |
|---|---|
| `M4_2026-12-03.hex` | 烧录文件 |
| `M4_2026-12-03.map` | Keil map |
| `M4_acceptance.md` | M4 验收报告 |
| `SHA256SUMS.txt` | 三文件 SHA256 |

## 复现要点

1. 硬件：NUCLEO-H723ZG + IMU660RC（3.3V、SCL=PB8/CN7-2、SDA=PB9/CN7-4、
   SA0=GND、CS=3V3、INT1=PE11/CN10-6）；
2. 烧录 `M4_2026-12-03.hex`；
3. 串口命令：
   - `'I'` 探测 WHO/复位；
   - `'C'` 配置 240 Hz/±4 g/±500 dps；
   - `'D'` 读一组数据；
   - `'R'` 真实源、`'S'` 回合成源；
   - `'T'` 触发事件窗口；
4. 主机：`m4_host_tool.py`（UART v2）/`m3_tcp_frame.py --real`（TCP v2）。

## 限制

- I2C 100 kHz；400 kHz 未评估；
- FIFO 未实现（stretch）；未标定；
- 30 min 周期帧采集 15/30，主机侧中断；DRDY/发布零丢样证据见 T7；
- 第二 IMU/LSM6DSRTR 留 M6，需重新评估。
