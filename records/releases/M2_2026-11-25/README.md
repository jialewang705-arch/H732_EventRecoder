# M2 固件归档（2026-11-25）

里程碑 **M2：RTOS 分工** 的固件二进制归档。
验收报告：`records/acceptance/2026-11-25_M2_acceptance.md`；
计划与进度：`docs/M2_PLAN.md`。

## 文件

| 文件 | 大小 | SHA256 |
|---|---|---|
| `M2_2026-11-25.hex` | 94,445 B | `44C681A9E19916210017F421F3BA60CF7178781FB9C4C9BC38738ED5DC4F7234` |
| `M2_2026-11-25.map` | 501,427 B | `2958EE6E3352818A302EBED89D988AA5C3B8E78C8FB37BFEE7D04AC0037B4BA0` |
| `firmware_build.log` | 1,876 B | `EDDB1CDDD5103099ECC553664E108CDAD0178C2161A018F0ECE25F9AC4F1F95A` |

（构建产物 `h723_event_recorder.axf` SHA256 `1876FE11AE5F354EEE110BD89531BDF92B7A443C39D8EFB3588D5F613C6F2E02`，
未归档，可由源码重建。）

## 构建信息

- 固件版本：`0.7.6-rtos-t6`（启动横幅 `BOOT H723_EventRecorder M2 fw=0.7.6-rtos-t6 …`）
- 工具链：Keil MDK 5.42 + **Arm Compiler 6.23**（AC5 无许可，见 ADR-0002）
- RTOS：**FreeRTOS V10.3.1**（ST STM32CubeH7 v1.12.1，commit `f5c0b7a2…`），
  port `GCC/ARM_CM4F`（AC6），heap_4 32 KiB；SysTick 归 RTOS，HAL 时基 **TIM7**（ADR-0009/0010）
- 工程：`firmware/h723_event_recorder`，构建命令 `tools\build_firmware.cmd`
- 尺寸：**Code 32,550 / RO-data 982 / RW-data 24 / ZI-data 203,624 B**；ROM 合计 33,556 B
- 结果：**0 Error 0 Warning**
- **可重复构建已复验**：clean rebuild 后 hex SHA256 与归档一致

## 功能（M2）

- 5 个任务：acq(6)/cmd(5)/window(4)/export(3)/health(1)，3+1 个队列（trigger/uart_rx/export/sample_ts）；
- TIM6 ISR → 时间戳队列 → acq 任务 → synth → 96 KiB 环（240 Hz）；
- USART3 RXNE 中断 + B1 EXTI → cmd 去抖 → trigger 队列；
- window 双缓冲（2×23,040 B）产出 960 条窗口；
- export 组 23,088 B 帧（44 B 头 + 960×24 B + CRC32），UART TX 中断非阻塞发送（TXE/TC + 完成信号量 +
  发送互斥），超时/错误计数并归还槽位；
- 健康行每秒原子输出：CPU 参考、heap/min、各任务栈 HWM、队列 cur/max、触发/窗口/导出计数、任务状态；
- 主机工具：`host_tools/m2_accept.py`（soak/storm/reset）、`m1_host_tool.py`、`m1_frame_parser.py`。

## 验收结论

- M2-A1–A8：7 项 PASS，1 项 **UNVERIFIED**（A5 UART 发送超时恢复，无法制造真实 TX 停滞）；
- 601 s 长稳：239.98 Hz、19/19 帧 CRC/seq/ts 通过、heap 19,664 B 稳定、栈 HWM 有余量；
- M1 回归：host tool 3/3 PASS（960 条/CRC/pattern）；
- **物理 B1 触发帧 PASS**（`trig=button`、flags bit3、960 条、CRC）。

## 已知限制 / 待办

1. **A5 超时恢复未实测**（只有代码路径审查），验收报告已标 UNVERIFIED；
2. **ISSUE-0007（开放）**：B1 触发帧后 health `cpu` 指标显示 92%（同 boot 空闲 4%、UART 同帧后 4%），
   原因待排查；不影响帧数据正确性；
3. 导出使用 UART TX **中断**而非 DMA（计划中 DMA 优先），每帧约 23k 次 TXE 中断，实测不影响 240 Hz；
4. 导出 2 s 内健康日志会丢 1 条/帧（`logdrop`），属设计内；
5. trigger 队列深度 4，突发触发按设计丢弃并计数；窗口任务串行，延迟触发的 pre 窗口会后移；
6. 无窗口消费时环按设计覆盖最旧（`ovw` 增大），窗口内 seq 仍连续。

## 复现

```bat
git checkout m2
tools\build_firmware.cmd
:: 期望 hex SHA256 = 44C681A9...7234
```

## 证据

- M2 验收报告：`records/acceptance/2026-11-25_M2_acceptance.md`
- T7 测量：`records/measurements/2026-11-25_M2_T7_accept/`
- 物理 B1 帧：`records/measurements/2026-11-25_B1_frame/`
- 会话记录：`records/sessions/2026-11-25_07_m2_t0.md` … `2026-11-25_15_b1_frame.md`
- 决策：ADR-0009（FreeRTOS 来源/port）、ADR-0010（FreeRTOS 集成方式）
