# M1-T5 测量记录：帧协议 + CRC32 + 串口导出（2026-11-25 10:45）

固件：T5 版本（`BOOT … M1 fw=0.6.0`），hex SHA256
`2DC2592623A70AD4F75FF645C810A2B5E14FB11BFA332DF44DFEA1DEAC6A36AC`。
板卡：NUCLEO-H723ZG；VCP=COM5 @115200 8N1；烧录日志 `../../build/2026-11-25_m1t5_flash.log`。

## 文件

| 文件 | 内容 |
|---|---|
| `uart_frame_raw.bin` | 第 1 次 `'T'` 触发的原始串口字节（含文本日志 + 1 帧） |
| `frame.bin` | 从原始抓包中提取的第 1 帧（23,088 B） |
| `summary.json` / `parse_output.txt` | 解析摘要与校验结果 |
| `uart_frame_raw2.bin` | 第 2 次触发（不复位）原始抓包 |
| `summary2.json` / `parse_output2.txt` | 第 2 帧解析摘要（event_id=2） |
| `sample_pattern_check.txt` | 合成模式逐样本复算（960 条，0 处不符） |
| `corrupt_frame_test.txt` | 人为翻转 1 字节后解析（CRC 失败、退出码 1） |

## 解析结果

第 1 帧：
```
frame[0] boot=0x65020003 event=1 trig=uart count=960 seq=[220..1179]
         ts=[924061..4920214] rate=239.98Hz
         flags=synthetic,trigger_uart crc=0x503B70F5
         crc_ok=True seq_ok=True ts_mono=True
```
设备侧日志：`EXPORT bytes=23088 crc=0x503B70F5 dur=2013395us`。

第 2 帧：
```
frame[0] boot=0x65020003 event=2 trig=uart count=960 seq=[9358..10317]
         ts=[39002107..42998261] rate=239.98Hz crc=0x9700E203
         crc_ok=True seq_ok=True ts_mono=True
```

## 核对

1. **长度**：44 + 960×24 + 4 = 23,088 B，与 `EXPORT bytes` 和抓包一致；
2. **CRC**：主机（Python 独立实现）与设备（C 实现）一致，两帧分别 0x503B70F5 / 0x9700E203；
3. **序号**：`seq_first..seq_last` 连续 960 条，无跳号/重复；
4. **时间戳**：单调递增；由首末样本算得速率 239.98 Hz（与标称一致）；
5. **模式**：960 条样本六轴值全部符合 `seq` 派生公式（0 mismatch）；
6. **坏帧**：翻转 1 字节后 CRC 失败、解析器返回 1（可检测）；
7. **event_id**：同 boot 第二次触发为 2；boot_id 保持 0x65020003；
8. **导出耗时**：2,013,395 µs ≈ 2.01 s（23,088 B @115200 理论 2.004 s）。

## 限制

- 导出阻塞约 2 s，期间新触发被忽略（`ign` 计数）；M2 改非阻塞。
- 无 ACK/重传；跨 boot 用 boot_id 区分，event_id 每 boot 从 1 开始。
- 合成数据（flags=synthetic），不代表真实传感器性能。
