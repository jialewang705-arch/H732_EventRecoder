# M1 固件归档（2026-11-25）

里程碑 **M1：软件数据源 + 有限事件窗口** 的固件二进制归档。
验收报告：`records/acceptance/2026-11-25_M1_acceptance.md`。

## 文件

| 文件 | 大小 | SHA256 |
|---|---|---|
| `M1_2026-11-25.hex` | 73,340 B | `2DC2592623A70AD4F75FF645C810A2B5E14FB11BFA332DF44DFEA1DEAC6A36AC` |
| `M1_2026-11-25.map` | 346,064 B | `9A08B9D4022D9DB095A038192339A462CCF85533D021E28EC76D7360299AE2E5` |

（构建产物 `h723_event_recorder.axf` SHA256 `04C1DDEE867356751DB704F860614E2759998D24268CC6E461FD56169959706E`，未归档，可由源码重建。）

## 构建信息

- 工具链：Keil MDK 5.42 + **Arm Compiler 6.23**（AC5 无许可，见 ADR-0002）
- 工程：`firmware/h723_event_recorder`，构建命令 `tools\build_firmware.cmd`
- 尺寸：**Code 25,050 / RO-data 982 / RW-data 20 / ZI-data 123,316 B**；ROM 合计 26,052 B
- 结果：0 Error 0 Warning
- **可重复构建已验证**：2026-11-25 重新 clean rebuild 的 hex SHA256 与归档一致
- 对应源码：T5 构建（commit `36cd845`），T6/T7 仅主机侧与验收，固件未变；tag `m1` 指向包含本归档的提交

## 功能与限制（M1）

- 240 Hz 合成源 → 96 KiB 环缓存（4096×24 B）→ 事件窗口（pre 480 + post 480）→
  二进制帧（44 B 头 + 960×24 B + CRC32）从 USART3 导出；帧协议见 `docs/PROTOCOL_M1.md`。
- 触发：UART `'T'`（M1 调试命令；物理 B1 按键受板级硬件限制，见 ISSUE-0006）。
- 已知限制：导出阻塞约 2.01 s；无 ACK/重传；数据为 synthetic；32 位 seq 回绕未处理；
  M2 起引入 RTOS 后再改非阻塞导出。

## 复现

```bat
git checkout m1
tools\build_firmware.cmd
:: 期望 hex SHA256 = 2DC25926...36AC
```

## 后续修正（2026-11-25，不影响本归档）

本归档固件 0.6.0 的 **B1 按键极性配置错误**（按了没反应，ISSUE-0006）。根因：MB1364 原理图中
B1 为**高电平有效**（接 VDD，R64 100k 下拉，SB51 接 PC13），而 0.6.0 配成“内部上拉+下降沿”。
master 上固件 **0.6.2** 已修复为“内部下拉+上升沿”，物理按键实测可触发。
本目录归档与 tag `m1` 保持不变（M1 验收使用 UART `'T'` 触发，结论不受影响）；
修复细节见 `records/measurements/2026-11-25_B1_button_diag/` 与 ISSUE-0006。
