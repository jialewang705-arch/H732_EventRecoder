# ISSUE-0003：自组装的 H7 固件包缺 Projects/Middlewares（M0 不阻塞，后续里程碑会阻塞）

状态：待官网 ZIP 复核

## 环境

- `D:\STM32Cube\Repository\STM32Cube_FW_H7_V1.12.1`（本会话组装，来源见 ADR-0001）
- 包内只有：`package.xml`、`README.md`、`LICENSE.md`、`Release_Notes.html`、`Drivers/`
- 缺：`Projects/`、`Middlewares/`、`Utilities/`、`Documentation/`、`Drivers/BSP/`

## 现象与影响

- M0（裸机 HAL 最小工程）不引用上述目录，CubeMX 能识别包版本并成功生成/构建，所以 **M0 不阻塞**。
- 到 M2（FreeRTOS）、M3（lwIP/以太网）、M4（BSP/传感器驱动）时需要 Middlewares 或 Projects/BSP，
  届时会以“找不到目录/组件”的形式暴露。

## 已做的验证

- CubeMX 日志：`New firmware version: STM32Cube FW_H7 V1.12.1`（`records/build/cubemx/gen_m0_03.log`）
- 生成工程和 0 error/0 warning 的构建：`records/build/2026-11-23_M0_evidence.md`
- HAL/CMSIS 关键文件存在性检查：`stm32h723xx.h`、`startup_stm32h723xx.s`、`system_stm32h7xx.c`、
  `stm32h7xx_hal_uart.c` 等齐备。

## 当前处理

- 先按 M0 需要的最小集合使用，并在 `docs/BUILD.md` §2 明确写出“这不是官网完整 ZIP”。
- 后续补包时：按 `codeload` 拉取对应子模块固定 commit 补齐，并在 ADR-0001 追加 commit 表；
  或（网络允许时）下载官网完整 ZIP 替换，记录 SHA256。

## 修复与回归

- 回归标准：`Projects/`（至少 Templates 与 NUCLEO-H723ZG 示例）与
  `Middlewares/Third_Party/FreeRTOS` 存在，且 CubeMX 仍识别同一版本号；M0 构建哈希不变（或变化可解释）。
- 待网络/时间允许后由下次会话处理；不影响本轮 M0 软件验收。
