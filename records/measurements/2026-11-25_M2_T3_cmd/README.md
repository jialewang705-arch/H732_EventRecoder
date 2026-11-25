# M2-T3 测量记录：命令/触发路径（2026-11-25 15:11 起）

固件：`0.7.3-rtos-t3`，hex SHA256
`A66D9529CA143BD689F884C2567A6F037CB147B42CE8846C94727D5636E8868B`。
板卡：NUCLEO-H723ZG；VCP=COM5 @115200 8N1。

## 文件

| 文件 | 内容 |
|---|---|
| `uart_trigger_capture.txt` | 复位后 1.2 s 基线 + 主机发 `'T'`×3 + 3 s 采集 |
| `button_single_capture.txt` | 180 s 窗口，用户单次按 B1（t≈79 s 出现一次触发） |
| `button_trigger_capture.txt` | 30 s 窗口，用户多次按压（5 次）的对照 |
| `m2t3_summary.txt` | 上述抓包的解析摘要（只保留 HEALTH 行） |

## 结果摘要

### UART `'T'` ×3

```
HEALTH t=1000 ... trig q=0 rx=0 drop=0 uart b=0 ... 
HEALTH t=2000 ... trig q=3 rx=3 drop=0 uart b=3 ...
```

`uart b=3` → `trig q=3` → `rx=3`，丢包 0；cmd 任务从通知/队列取出 `'T'` 并投递 trigger。

### B1 单次按压（180 s）

```
HEALTH t=78000 ... trig q=0 rx=0 drop=0 ... btn=0
HEALTH t=79000 ... trig q=1 rx=1 drop=0 ... btn=1
...（直到 180 s 保持 1/1/1）
```

- `btn`（EXTI 原始计数）1、`trig q` 1、`rx` 1、`drop=0`；
- 按前/按后无多余事件 → 去抖与上升沿配置正常。

### 多次按压对照

`button_trigger_capture.txt`：5 次按压 → `btn=5`、`trig q=5`、`rx=5`、`drop=0`。

## 过程中观察/异常（如实记录）

1. **抓包窗口与问答时序**：有两次抓包（10 s/20 s）用户没来得及在窗口内按下，导致 `btn=0`；
   改成 180 s 窗口后一次通过。这是交互时序，不是固件问题。
2. **COM5 `ClearCommError`（PermissionError 13）**：在我强制 kill 一个正在读串口的 python 进程后出现；
   重新打开端口即恢复，与固件/板子无关。
3. **ring `ovw` 持续增长**：180 s 内 `p≈43k`、`ovw≈39k`——window 任务（T1 骨架）还没消费环，
   按设计覆盖最旧；T4 接窗口状态机后正常。
4. `cmd` 栈 HWM 351–357/384 words；heap 19,968 B 且 min 不变。
