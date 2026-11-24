# M0 固件归档（2026-11-23）

这是 M0 阶段“能构建、能链接”的固件归档。**尚未烧录、未做实物验证**（本轮无 ST-LINK 连接）。

| 文件 | 大小 | SHA256 |
|---|---|---|
| `M0_Bringup.hex` | 39,815 B | `368D438349E9955DCEDF813A901702FB1286F87D6BCBDC79FAE8C4845E1FD811` |
| `M0_Bringup.map` | 293,007 B | `C28077716BF19980D2375DFD54EC0DEEA44CB4DDCDE1CE3A95AD868638468DB0` |

- 工具链：Keil MDK 5.42 + Arm Compiler 6.23；CubeMX 6.16.1 + STM32Cube_FW_H7 V1.12.1 + STM32H7xx_DFP 4.1.3
- 源提交：见项目 git 基线提交（`git log`），`firmware/M0_Bringup` 下的 `.ioc`/`Src`/`Inc`/`MDK-ARM` 工程文件
- 尺寸：Code 13,298 B；RO 822 B；RW 16 B；ZI 1,792 B；占 Flash 14,160 / 1,048,576 B
- 重建：项目根执行 `tools\build_m0.cmd`，两次 clean rebuild 的 hex 哈希应与上表一致
- 证据：`records/build/2026-11-23_M0_evidence.md`、`records/build/2026-11-23_m0_build.log`
- 固件行为（设计值，未实测）：LD1(PB0) 1 Hz 翻转；USART3 115200 8N1 打印
  `BOOT H723_EventRecorder M0 fw=0.1.0` 和每 500 ms 的 `tick=N`

未验证项清单见 `records/issues/ISSUE-0002_board_not_connected.md`。

---

## 附注（2026-11-23 同日改名）

本归档是**改名之前**（工程名 `M0_Bringup`）的构建产物，保留原名不改写。同日已把工程改名为
`firmware/h723_event_recorder`（ADR-0005）：

- **`M0_Bringup.hex` 的 SHA256 与改名后重建的 `h723_event_recorder.hex` 完全相同**
  （`368D4383…F811`），即改名没有改变固件；
- 改名后 `.map`/`.axf` 的哈希会因路径/调试信息变化而不同，属预期；
- 重建命令现在是 `tools\build_firmware.cmd`，证据目录 `records/build/`。

---

## M0 验收通过（2026-11-24）

本归档的固件就是 M0 最终验收版本，hex SHA256 未变（`368D4383…F811`）。
硬件验收证据：`records/measurements/2026-11-24_M0_serial/`（串口原始日志、复位测试、pyocd 目标检查、
Keil GUI 断点截图）；里程碑 tag：`m0`（tag 说明含验证项与证据路径）。
