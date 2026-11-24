# ISSUE-0004：Keil 命令行下载（UV4 -f）后目标不自动运行，需要复位

状态：已定位（工程配置行为，非固件缺陷），待 Keil GUI 侧确认

## 环境

- Keil MDK 5.42 + AC6.23；ST-LINK V3（固件 V3J17M10B6S1）；NUCLEO-H723ZG
- 固件：`firmware/h723_event_recorder`，hex SHA256 `368D4383…F811`

## 现象与最小复现步骤

1. `UV4.exe -f firmware\h723_event_recorder\MDK-ARM\h723_event_recorder.uvprojx -j0 -o flash.log`
2. 日志显示 `Erase Done. Programming Done. Verify OK. Flash Load finished`，退出码 0。
3. 立即打开 COM5（115200）监听 8 s：**没有任何数据**；预期应有 `BOOT …` 和 `tick=`。
4. 用 pyocd 复位（`pyocd reset -t stm32h723xx`）后，串口立刻出现 `BOOT H723_EventRecorder M0 fw=0.1.0` 与
   `tick=1…`，LED 引脚 PB0 采样也出现 0/1 翻转。

## 预期与实际

- 预期：下载完成后目标复位并运行新固件（"Reset and Run"）。
- 实际：下载后目标停留在 halt/复位后的停止状态；**按一次复位后正常运行**。
  因此固件本身正常，只是命令行下载流程没有自动复位运行。

## 原始日志/证据路径

- 烧录日志：`records/build/2026-11-24_flash_attempt1.log`、`2026-11-24_flash_attempt2.log`
- 下载后静默：`records/measurements/2026-11-24_M0_serial/run_after_flash_raw.txt`
- 复位后运行：`after_pyocd_reset_raw.txt`、`reset_repeatability_raw.txt`、`target_check.txt`

## 已排除的假设及实验

- "串口/波特率错"：复位后同一 COM5/115200 立刻有正确日志 → 排除。
- "固件没跑起来/时钟卡死"：复位后 banner、tick、PB0 翻转都正常 → 排除。
- "下载失败"：日志 `Verify OK`、退出码 0 → 排除。
- "pyocd 把目标弄活"：pyocd 只是复位；同一操作在 Keil 下载后也可复现（复位即运行）。

## 当前假设

Keil 的 Flash Download 选项 "Reset and Run" 未勾选（工程/调试器配置默认值），因此 UV4 `-f`
下载完成后不复位运行。这是 Keil 的行为，不是固件或 ST-LINK 的兼容性问题。

## 修复与回归

- 临时做法（已验证）：下载后按板上 **B2 RESET**，或 `pyocd reset -t stm32h723xx`。
- 推荐做法（需在 Keil GUI 里点一次，属用户操作）：
  `Options for Target → Utilities → Settings → Flash Download → 勾选 "Reset and Run"`，保存工程。
  之后 `UV4 -f` 理论上会下载后自动运行；需复查一次并更新本 ISSUE。
- 回归标准：`UV4 -f` 完成后 2 s 内 COM5 出现 `BOOT …`（无需外部复位）。
