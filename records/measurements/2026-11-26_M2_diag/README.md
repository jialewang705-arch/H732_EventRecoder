# M2 遗留诊断：A5 UART 超时注入 + ISSUE-0007 CPU 指标（2026-11-26）

固件：`0.8.2-rtos-m2diag`（M3-T1a + M2 诊断钩子）。
- A5 注入测试时 hex SHA256 `914D8FCE209E6B4F6FB38ED197DD39E61B50713FF2BE6B467EF5A32E280DEB6A`
  （注入钩子 + `rt` 原始计数，尚未加 `'B'` 命令）；
- ISSUE-0007 对照时 hex SHA256 `553C75B20458FFF07D0137EF6043B206B3DB75ECE664024BEAB0CB3AE4A7D7BE`
  （增加软件模拟按键 `'B'`）。

## A5：UART 发送超时/恢复注入（PASS，有边界说明）

**注入方式**：UART 命令 `'X'` → `app_uart_test_stall_tc_once()` → 下一次帧发送的 TC 完成中断
不 give `g_uart_tx_done`；export 等 4000 ms 超时 → `app_uart_abort_tx()` → `g_export_timeout++`。
**边界**：注入点在“整帧已发完、TC 完成”处，因此帧字节实际已完整发出（host 仍可解析），
验证的是**完成信号丢失/超时/恢复路径**，不是“中途截断帧”的物理错帧场景。

测试序列（`scripts/a5_inject_test.py`）：启动 1 s 后发 `'T'`+`'X'`，13.5 s 发 `'T#2'`，22 s 发 `'T#3'`，抓 30 s。

关键健康行：

```
t= 2000 ... uart b=2 ... inj=1/0 ...                                  # X 已收到，等待帧
t= 8000 ... exp done=1 ok=0 to=1 err=0 logdrop=3 ... hz=240         # 超时路径执行，采集仍 240 Hz
t=19000 ... exp done=2 ok=1 to=1 ... win rd=2 ok=1 bad=1
t=27000 ... exp done=3 ok=2 to=1 ... win rd=3 ok=2 bad=1
```

- `inj=1/1`：X 请求 1 次、真正抑制 TC 完成 1 次；
- `exp to=1`：超时计数 +1；`ok` 未增加；无死锁，任务继续；
- `hz=240` 全程、heap 12,624 B 稳定；
- 后续两次触发恢复：`ok=1→2`；
- 离线解析 `a5_inject_raw3.bin`：**3 个帧 CRC/seq/ts 全通过**（注入帧字节实际完整；见边界说明）。

**结论**：A5 的超时/中止/恢复路径已验证（PASS，注入方式有明确边界）；不声称“物理中途断帧”已验证。

## ISSUE-0007：B1 触发后 cpu=92% —— 根因：DWT CYCCNT 时基未启用（已修复）

### 关键发现

1. **5 分钟无按键抓包**（`issue7_cpu100_no_btn_raw.bin`）：301 行 HEALTH，`btn=0` 全程，
   却出现 `cpu=100%`、`rt i=0 t=0` —— 证明 100% 与 B1 无关，是**指标时基失效**；
2. 原 `rtos_run_time_init()` 未写 **DWT 解锁寄存器 LAR**（0xC5ACCE55）；Cortex-M7 DWT 默认锁定，
   部分启动里 `CTRL/CYCCNT` 写入被忽略 → CYCCNT=0 → `cpu` 异常；
3. 修复（`firmware/app/app_rtos.c`：先 `DWT->LAR=0xC5ACCE55` 再使能 CYCCNT）后，
   用 `scripts/dwt_lock_test.py` 在“复位后先锁 DWT 再启动”的条件下验证：
   `0.8.3-rtos-m2diag` 健康行 `cpu=4~5%`、`rt i≈184M / t≈192M`、240 Hz 正常
   （`dwt_lock_test_raw_fw083.bin`）。
4. 物理 B1 的 92% 没有逐帧复现（两次抓包窗口内 `btn=0`，用户未按到），但同类指标异常根因已消除；
   ISSUE-0007 状态：**已定位并修复（指标伪影）**，保留观察。

## 文件

| 文件 | 内容 |
|---|---|
| `a5_inject_raw3.bin` | A5 注入+恢复完整串口原始流（30 s） |
| `a5_inject_parse3.json` | 离线解析：3 帧 CRC/seq/ts 全通过 |
| `issue7_sim_raw.bin` | 软件模拟 `'B'` 触发 + `'T'` 对照的原始流 |
| `issue7_pin_b1_raw.bin` | pyocd 引脚级 B1 注入（PC13 高 200 ms）原始流 |
| `issue7_cpu100_no_btn_raw.bin` | 5 分钟无按键抓包：`cpu=100%`、`rt=0`、`btn=0`（根因证据） |
| `dwt_lock_test_raw_fw083.bin` | 锁定 DWT 启动 + 修复后：`cpu=4~5%`、`rt` 正常 |
| `scripts/a5_inject_test.py` | A5 注入测试脚本（需 pyocd + pyserial，COM5） |
| `scripts/issue7_sim_trigger.py` | 软件模拟按键对照脚本 |
| `scripts/issue7_pin_b1.py` | 引脚级 B1 注入脚本（会临时切 PC13 输出，200 ms 后恢复） |
| `scripts/issue7_cpu100_capture.py` | 5 分钟健康行抓包（复现 cpu=100/rt=0） |
| `scripts/dwt_state_probe.py` | 读 DWT CTRL/CYCCNT/LAR 状态 |
| `scripts/dwt_lock_test.py` | 锁 DWT 后启动，验证修复 |
| `scripts/boot_capture.py` | 跨复位抓 BOOT/NET/HEALTH |

## 限制

- A5 注入是“TC 完成信号丢失”，不是物理中途截断；若以后需要更严格，可在 TX 半程关 TXE 模拟部分帧。
- ISSUE-0007 的物理 B1 92% 未逐帧复现；当前结论基于“无按键也出现 100%/rt=0”与受控 DWT 锁测试。
- 测试钩子（`'X'`、`'B'`）目前编入诊断固件；M3 正式版前应加编译开关或移除。
