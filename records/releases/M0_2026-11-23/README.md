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
