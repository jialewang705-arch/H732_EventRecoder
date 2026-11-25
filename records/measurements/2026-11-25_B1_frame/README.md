# 物理 B1 触发帧测试（2026-11-25 18:41）

固件：`0.7.6-rtos-t6`，hex SHA256
`44C681A9E19916210017F421F3BA60CF7178781FB9C4C9BC38738ED5DC4F7234`。
板卡：NUCLEO-H723ZG；VCP=COM5 @115200 8N1。

## 目的

补齐 M2 验收待补项：**物理按下蓝色 B1**，确认走 `B1 EXTI → cmd 去抖 → trigger → window → export`
链路的帧，且 `trig=button`、`flags` 含 `trigger_button`。

## 方法

- 目标保持运行 `0.7.6-rtos-t6`；
- `pyocd reset_and_halt` → 打开串口 → `resume` → 抓包；
- 用户在抓包期间**按一次 B1**（按下再松开）；
- 脚本扫描 `ER 01 01` + 44 B 头里的 `frame_len`，收满 23,088 B 即判定一帧并停止（120 s 上限）；
- 主机用 `m1_frame_parser.py` 独立解析 CRC/seq/ts/flags。

## 结果：PASS

```
FRAME FOUND len=23088 elapsed=18.323

frame[0] boot=0x65020027 event=1 trig=button count=960
         seq=[2962..3921] ts=[12350783..16346936] rate=239.98Hz
         flags=synthetic,trigger_button
         crc=0xB2E7A19D crc_ok=True seq_ok=True ts_mono=True
```

- `trig=button`（帧头 trigger_reason=1），`flags` 含 **trigger_button**（bit3）；
- 960 条连续 seq（2962..3921）、时间戳单调、主机 CRC 通过、239.98 Hz；
- 抓到的 HEALTH 行显示：`btn=1`、`trig q=1 rx=1 drop=0`、窗口 capture 中 `free=1`；
- 帧结束后补采：`win rd=1 ok=1 bad=0`、`exp done=1 ok=1 to=0 err=0`、`last=2962-3921`。

## 文件

| 文件 | 内容 |
|---|---|
| `b1_capture.bin` | 原始串口流（BOOT/HEALTH + 1 帧） |
| `b1_frame.bin` | 主机提取的 23,088 B 帧 |
| `b1_frame_summary.json` | 解析摘要 |
| `b1_console.txt` | 抓包脚本输出（帧找到 + HEALTH 行） |
| `b1_after_frame_health.txt` / `b1_after_frame_health2.txt` | 帧后补采的健康行（win/exp 计数、last span） |

## 观察（待排查，不影响本帧结论）

- 帧后健康行 `cpu` 显示 **92%**（此前同一 boot 空闲为 4%），持续数十秒；
- 对照实验：**UART `'T'` 触发**的同样一帧，导出后 `cpu` 仍为 4%；关闭/重开串口不能复现 92%；
- 暂未定位原因，已记录 **ISSUE-0007**；可能是 runtime stats/CPU 指标口径问题，也可能是 B1 路径引入的
  某种高频中断/唤醒，需在 T8 或后续用更细粒度计数排查。
- 本帧的数据正确性（CRC/seq/ts/flags/窗口/导出计数）不受该观察影响。
