# M3 release：NUCLEO-H723ZG FreeRTOS + lwIP TCP 事件帧

- 日期：2026-11-28
- tag：**`m3`**（annotated，指向 T8 归档提交；不移动 `m1`/`m2`）
- 固件版本：`0.8.6-rtos-m3t6`
- hex：`M3_2026-11-28.hex`
- hex SHA256：`3C77AD764FAF752DBC6EF22F5BFF3A01D6D545FBF989F03AF8D45F77ABDBAD99`
- hex 大小：241,567 B
- map：`M3_2026-11-28.map`
- 工程：`firmware/h723_event_recorder/`；构建：`tools\build_firmware.cmd`

## 构建

| 项目 | 值 |
|---|---|
| Toolchain | Keil MDK 5.42 / Arm Compiler 6.23 |
| CubeMX | 6.16.1-RC2 |
| lwIP | ST 2.1.2（STM32CubeH7 V1.12.1） |
| FreeRTOS | ST V10.3.1（port GCC/ARM_CM4F，AC6 验证） |
| 结果 | **0 error / 0 warning** |
| Code / RO / RW / ZI | 84,390 / 1,418 / **56** / 255,212 B |
| 烧录 | **Erase Done / Programming Done / Verify OK**（无 Partial/No Algorithm） |

> T5 起使用 `MDK-ARM/h723_event_recorder.sct`（ETH 描述符/RX 池 → D2 UNINIT；MPU non-cacheable；
> I/D-Cache 开启），不再出现旧版 D2 绝对段的 Partial 烧录。

## 验收（M3-A1..A8）

详细报告：`M3_acceptance.md`；原始证据：`records/measurements/2026-11-28_M3_T7/`、
`records/measurements/2026-11-28_M3_T7_reseat/`。

| # | 项 | 结果 |
|---|---|---|
| A1 | PHY/link | LAN8742A（PHY ID 0x0007/0xC131）；**100 Mbps / Full Duplex**，link 可读 |
| A2 | ping/ARP | **100/100**，0% loss；ARP 正常 |
| A3 | TCP 帧 | **10/10**，23,088 B/帧，CRC/seq/ts 全通过 |
| A4 | 断连/恢复 | 物理拔线 5 s：`net C` 1→3，恢复后 ping 10/10、TCP 帧通过 |
| A5 | 限速/慢消费者 | 不读 30 s：连接关闭/发送有界；采集 240 Hz；重连帧通过 |
| A6 | 缓存/DMA + 长稳 | scatter/MPU/Cache 证据；插紧后 10 min soak **20/20** 帧 |
| A7 | M1/M2 回归 | 240 Hz、960 条、UART 帧 1/1 通过；M1/M2 原验收不回归 |
| A8 | 资源/可观测 | Flash/RAM 在预算；`NET` 健康行字段齐全，host parser 无缺失 |

## 关键实现

- 5 个 app 任务 + `net_task`（优先级 2）：netconn TCP server `192.168.1.50:5000`；
- export 有 TCP 客户端时走网络，否则 UART（互斥，避免双发）；
- 网络发送有界：`LWIP_SO_SNDTIMEO` + `netconn_write_partly` 分块，2 s send timeout；
- TCP 断连检测/重连；慢消费者失败计数；
- HEALTH + NET 健康行：link/speed/duplex、连接/TX/RX/drop/error、ETH 计数；
- T5：scatter 文件 + MPU region1/2 non-cacheable + I/D-Cache；
- 主机工具：`host_tools/m3_tcp_frame.py`、`m3_slow_consumer.py`、`m3_health_parse.py`、`m3_soak.py`。

## 已知限制/观察（不阻塞 M3 验收，但保留）

1. DWT `cpu=100%/rt=0` 偶发（ISSUE-0007 类观察项），不影响网络/采集；
2. MPU lwIP heap 区若设为 `shareable`，23 KB TCP 帧会失败，当前用 **not shareable**（机制待查）；
3. A5 物理中途断帧未验证（M2 的 A5 是软件注入完成信号丢失）；
4. B1 按键在 M3 未重复验收（M1/M2 已验收；本阶段未改按键逻辑）；
5. 首次 10 min soak 在链路降为 10M/半双工时不可达；插紧恢复 100M 后 20/20，
   记录 ISSUE-0010 已关闭（归因 link/网线接触）。

## 复现

```bat
tools\build_firmware.cmd
:: Keil: open firmware/h723_event_recorder/MDK-ARM/h723_event_recorder.uvprojx, build
:: Flash via Keil (ST-LINK V3)
:: Host:
python host_tools\m3_tcp_frame.py --port COM5
python host_tools\m3_health_parse.py <capture.txt>
```

## 证据索引

| 阶段 | 路径 |
|---|---|
| T1b ping/ARP | `records/measurements/2026-11-28_M3_T1b/` |
| T2 TCP 10/10 | `records/measurements/2026-11-28_M3_T2/` |
| T3 拔插 | `records/measurements/2026-11-28_M3_T3/` |
| T4 慢消费者 | `records/measurements/2026-11-28_M3_T4/` |
| T5 scatter/MPU/Cache | `records/measurements/2026-11-28_M3_T5/` |
| T6 NET 健康 | `records/measurements/2026-11-28_M3_T6/` |
| T7 验收/长稳 | `records/measurements/2026-11-28_M3_T7/`、`..._T7_reseat/` |
| 验收报告 | `records/acceptance/2026-11-28_M3_acceptance.md` |
| 关键 issues | `records/issues/ISSUE-0008/0009/0010` |
