# 固件目录

当前只有一个应用工程：`M0_Bringup/`（CubeMX 从 NUCLEO-H723ZG 板配置生成 + 少量 USER CODE）。
`app/ bsp/ drivers_adapter/ protocol/` 仍只是后续业务模块的边界预留，**没有代码**。

## M0_Bringup 是什么

最小可构建固件，用来验证工具链、时钟、下载调试通路和串口观察手段：

| 功能 | 引脚/外设 | 说明 |
|---|---|---|
| LED 心跳 | PB0（LD1 绿色，高电平点亮） | 每 500 ms 翻转，1 Hz 可见 |
| 串口日志 | USART3，PD8=TX / PD9=RX，115200 8N1 | 板载 ST-LINK VCP，复位后打印 `BOOT … fw=0.1.0`，之后每 500 ms 打印 `tick=N` |
| 调试 | SWD PA13/PA14 | 未接板，未验证 |

LED/串口/按钮的板级事实来自 UM2407（NUCLEO-H723ZG 用户手册）：
LD1=PB0、LD2=PE1、LD3=PB14，均为高电平点亮；B1 用户键=PC13；VCP 默认接 USART3（SB12/SB19 ON）。

## 生成代码与自写代码的边界

- `Src/main.c` 里只在 `/* USER CODE BEGIN … */` 与 `/* USER CODE END … */` 之间写代码。
  CubeMX 重新生成时这些区域会保留；区域外的手改会丢。
- `Drivers/`、`MDK-ARM/` 和 `Src/` 的其他文件都是 CubeMX 生成物。**`Drivers/` 不进 git**
  （61 MB，可由 `docs/BUILD.md` 里的固件包重新生成）。
- 每次 CubeMX 重新生成后，`MDK-ARM/M0_Bringup.uvprojx` 会退回 AC5，必须重跑
  `tools\set_ac6.ps1`（`tools\build_m0.cmd` 会自动做）。

## 构建

```bat
tools\build_m0.cmd
```

详细依赖、版本、可重复性证据、失败定位见 `docs/BUILD.md`。

## 重新生成工程（改 .ioc 后）

用 `config load firmware\M0_Bringup\M0_Bringup.ioc`（不是板级模板）再 `project generate`，
参考 `docs/BUILD.md` §3。注意：`loadboard` 会弹 GUI 对话框、命令行会挂住；不要把
`references/cubemx` 里的板级 `.ioc` 当成已经生成的应用工程。

## 当前状态（2026-11-23）

- 代码已生成：是
- 编译通过：是（AC6.23，0 error 0 warning，日志 `records/build/2026-11-23_m0_build.log`）
- 链接通过：是（map/hex 已归档 `records/build/`）
- 烧录成功：**未验证**（未检测到 ST-LINK）
- 实物功能（LED/串口/复位重复）：**未验证**
