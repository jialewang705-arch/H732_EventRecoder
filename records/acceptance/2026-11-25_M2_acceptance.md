# M2 验收报告：RTOS 分工（2026-11-25）

固件：`0.7.6-rtos-t6`（M2-T6 快照），hex SHA256
`44C681A9E19916210017F421F3BA60CF7178781FB9C4C9BC38738ED5DC4F7234`。
里程碑文档：`docs/MILESTONES.md` M2；计划：`docs/M2_PLAN.md`。
测试工具：`host_tools/m2_accept.py`、`host_tools/m1_host_tool.py`、`host_tools/m1_frame_parser.py`。
原始数据：`records/measurements/2026-11-25_M2_T7_accept/`。

## 结论

**M2 核心目标达到**：采集/命令/窗口/导出/健康 5 任务分工完成；慢消费者（2 s 帧导出）期间采集保持
239.98 Hz、无丢样；资源有界（heap 最低水位稳定、栈 HWM 有余量）；超时/错误路径已实现但未实测。
M1 关键回归通过（帧格式/CRC/960 条/synth pattern/主机工具）。
**物理 B1 触发帧已于 2026-11-25 补测通过**（见文末“补充”）。
**1 项未验证**：UART 发送超时恢复；另有 1 项观察（B1 帧后 cpu 指标异常，见 ISSUE-0007，不阻塞数据正确性）。

## M2 验收表（M2-A1–A8）

| # | 验收项 | 实测 | 判定 |
|---|---|---|---|
| M2-A1 | 采集速率 240 Hz ±1% | 601 s 平均 **239.98 Hz**（144,228 样本；偏差 0.008%） | **PASS** |
| M2-A2 | 慢消费者隔离 | 19 帧 × 2 s 导出期间：`isr==produced`、采集 240 Hz、无通知/队列丢弃；2 s 窗口+2 s 发送串行、采集从不等待 | **PASS（有条件）**：主机“完全停读”无法在 VCP 上构造，发送不依赖主机读取；真正 UART 阻塞场景见 A5 未验证 |
| M2-A3 | 队列/资源有界 | 风暴 15 触发：`trig drop=10`、`win drop=3`、`trig q max=3`；无 `bad` 帧；heap 最低水位不降 | **PASS** |
| M2-A4 | 栈水位 | 601 s 最小 HWM（word）：acq 478/512、cmd 351/384、win 463/512、exp 457/512、health 331/384、idle 238/256 | **PASS**（余量均 ≥ 70%） |
| M2-A5 | 超时/错误恢复 | 路径已实现（互斥 1 s、完成 4 s、abort+计数），验收当时无法构造真实 UART TX 停滞 | **当时 UNVERIFIED**；2026-11-26 补充注入验收 PASS（完成信号丢失→4 s 超时→中止→恢复，采集 240 Hz；边界见 [补充验收](2026-11-26_M2_A5_injection.md)） |
| M2-A6 | M1 回归 | host tool 3/3 帧：960 条、CRC、seq、ts、synth pattern 全通过；601 s 内 19 帧全通过；复位 boot_id 递增；UART `'T'` 触发正常 | **PASS** |
| M2-A7 | 健康日志可解析 | `m2_accept.py` 解析 601 s 的 568 行 HEALTH（字段完整、dt/速率/队列/计数可读） | **PASS** |
| M2-A8 | 资源有界 | map：RW_IRAM2 200,240 / 327,680 B（AXI 余量 127,440 B）；heap 最低 19,664 B 稳定；无运行期分配 | **PASS** |

## M1 回归对照（关键项）

| M1 项 | 本轮结果 |
|---|---|
| A1 速率 | 601 s 平均 239.98 Hz（M1 当时 239.98196 Hz） |
| A2 10 帧 × 960 条 + pattern | 3 帧 host tool pattern=True；19 帧 CRC/seq/ts 通过 |
| A3 窗口 960 条 | 全部帧 `count=960`、`pre_truncated=false`、`post_lost=false` |
| A4 复位 event/boot_id | 3 次复位 boot_id 递增、`bk=1`（pyocd 双复位 → +2，已知） |
| A5 帧协议/CRC | 主机独立 CRC 全部通过；flags = synthetic + trigger_uart（18） |
| A6 主机工具 | `m1_host_tool.py` RESULT: PASS（3/3） |
| A7 坏帧拒绝 | M2 未重新注入坏帧（M1 证据仍有效）；本轮 parser errors=0（无坏帧可拒绝） |
| A8 10 分钟长稳 | 601 s、0 重启、速率稳定、19 帧成功 |

## 未验证 / 待补

1. **M2-A5 超时恢复**：验收当时无法在现有条件制造真实 UART TX 停滞；2026-11-26 用
   “抑制 TC 完成信号”的软件注入补齐了超时/中止/恢复路径（PASS，边界见
   [`2026-11-26_M2_A5_injection.md`](2026-11-26_M2_A5_injection.md)）；物理中途断帧仍未验证。
2. **物理 B1 触发帧**：已于 2026-11-25 18:41 补测 **PASS**（见文末“补充”）。
3. 主机“完全停读/慢读”对 VCP 的行为未测；固件发送不依赖主机读取，无法从主机侧制造背压。
4. CPU/ISR 占用未精确测量（runtime stats 口径限制，见 T6 证据）；B1 帧后出现 cpu=92% 的异常观察，
   已记录 ISSUE-0007，待排查（不影响帧数据正确性）。

## 补充：物理 B1 触发帧（2026-11-25 18:41，PASS）

用户按一次 B1，抓包解析到 23,088 B 帧：

```
frame[0] boot=0x65020027 event=1 trig=button count=960
         seq=[2962..3921] ts=[12350783..16346936] rate=239.98Hz
         flags=synthetic,trigger_button crc=0xB2E7A19D
         crc_ok=True seq_ok=True ts_mono=True
```

- `trig=button`、flags 含 `trigger_button`（bit3）、CRC/seq/ts 全部通过；
- HEALTH：`btn=1`、`trig q=1 rx=1 drop=0`、`win rd=1 ok=1 bad=0`、`exp done=1 ok=1 to=0 err=0`；
- 证据：`records/measurements/2026-11-25_B1_frame/`；
- 观察：该帧后 `cpu` 指标显示 92%（同 boot 空闲为 4%，UART 触发同帧后为 4%），原因待查，
  见 `records/issues/ISSUE-0007_cpu_metric_anomaly.md`；不影响本帧与 M2 数据正确性结论。

## 签字/状态

- 软件验收（自动测试部分）：**通过**（待补 B1 物理帧与超时故障注入后完全关闭）。
- 证据可复现：`host_tools/m2_accept.py` + 上述原始数据；固件哈希见上。
