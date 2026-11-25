# M1 事件窗口帧协议（v1，2026-11-25 冻结）

状态：**M1 已实现并验证**（T5，2026-11-25）。用于 USART3 从设备向主机导出一次事件窗口。
验证证据：`records/measurements/2026-11-25_M1_T5_frame/`（两帧 CRC/seq/ts 通过、坏帧可拒绝）。
M2/M3 引入网络/控制面时在此基础上升级版本，不改 v1 语义。

## 1. 总体

```
[44 B 帧头][N × 24 B 样本][4 B CRC32]
```

- 全部字段**小端**（LE）；
- `N = sample_count`，M1 固定 960（前 2 s + 后 2 s @ 240 Hz，实际以头字段为准）；
- 设备不缓存整帧：边编码边发送，CRC 增量计算；主机先读 44 B 头，再按长度收齐，最后校验 CRC；
- 帧与文本日志可混在同一串口流里：主机按 magic `'E','R'` 扫描同步。

## 2. 帧头（44 B）

| 偏移 | 长度 | 字段 | 说明 |
|---|---|---|---|
| 0 | 2 | magic | `'E'(0x45)`, `'R'(0x52)` |
| 2 | 1 | version | `0x01` |
| 3 | 1 | msg_type | `0x01` = EVENT_WINDOW |
| 4 | 1 | trigger_reason | 0=none, 1=button, 2=uart |
| 5 | 1 | reserved0 | 0 |
| 6 | 4 | boot_id | 本次启动标识（RTC 备份寄存器 + UID，见 T1） |
| 10 | 4 | event_id | 每个 boot 内成功触发次数（从 1 开始） |
| 14 | 2 | sample_rate_hz | 标称采样率，M1=240 |
| 16 | 2 | pre_ms | 触发前窗口，M1=2000 |
| 18 | 2 | post_ms | 触发后窗口，M1=2000 |
| 20 | 2 | sample_count | 本帧样本数 N |
| 22 | 4 | seq_first | 第一个样本的 sample_seq |
| 26 | 8 | ts_first_us | 第一个样本的 64 位微秒时间戳 |
| 34 | 2 | flags | 见 §3 |
| 36 | 4 | payload_len | `N × 24` |
| 40 | 4 | frame_len | `44 + payload_len + 4`（含尾部 CRC） |

## 3. flags

| bit | 名称 | 含义 |
|---|---|---|
| 0 | PRE_TRUNCATED | 触发时环内不足 pre 样本（开机早期） |
| 1 | SYNTHETIC | 合成数据源（M1 恒为 1，不得当作真实传感器数据） |
| 2 | POST_LOST | 追 post 时出现读不到（正常应为 0） |
| 3 | TRIG_BUTTON | 触发来源为按键 |
| 4 | TRIG_UART | 触发来源为 UART `'T'` |

## 4. 样本（24 B，LE）

| 偏移 | 长度 | 字段 |
|---|---|---|
| 0 | 8 | ts_us（u64） |
| 8 | 4 | sample_seq（u32） |
| 12 | 2 | ax（i16） |
| 14 | 2 | ay（i16） |
| 16 | 2 | az（i16） |
| 18 | 2 | gx（i16） |
| 20 | 2 | gy（i16） |
| 22 | 2 | gz（i16） |

M1 合成源：`ax = seq & 0x7FFF`，其余通道为 `seq × {31,47,61,73,89} & 0x7FFF`，
主机可逐条复算，用于发现错位/跳号。

## 5. CRC

- 算法：**CRC-32/MPEG-2**：poly `0x04C11DB7`，init `0xFFFFFFFF`，不反射，xorout `0x00000000`；
- 覆盖范围：`frame[0 .. frame_len-5]`（帧头 + 全部样本，不含末尾 4 B CRC 本身）；
- 已知测试向量：ASCII `"123456789"` → `0x0376E6E7`（主机单测与设备端共用）。

## 6. 主机解析

```text
python host_tools/m1_frame_parser.py raw_capture.bin --out-frame frame.bin --json summary.json
```

- 输入：串口原始字节（可含文本日志）；按 magic 扫描；
- 校验：版本/类型、长度自洽、CRC、样本 seq 连续、ts 单调；
- 输出：帧摘要（boot_id/event_id/触发来源/样本数/序号范围/速率/flags/CRC）与可选 JSON；
- 返回码：0=至少 1 个合法帧，1=无帧或校验失败。

## 7. 已知限制（M1）

- 帧只走 USART3，115200 下 23 KB 约 2 s，**阻塞主循环**；M2 改 RTOS/非阻塞。
- 没有 ACK/重传；丢字节即整帧作废，靠 CRC 发现（M3 控制面再设计可靠导出）。
- `event_id` 每 boot 重置；跨重启用 `boot_id` 区分，不能只靠 event_id 拼接。
- 样本序号 32 位回绕（约 207 天 @240 Hz）未处理，M1 不承诺超长运行。
- 合成数据 flags 恒置 SYNTHETIC；M4 接真实 IMU 后必须清除该位并另立协议版本。
