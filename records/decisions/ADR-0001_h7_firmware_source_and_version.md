# ADR-0001：H7 固件包来源与版本固定为 STM32Cube_FW_H7 V1.12.1

日期：2026-11-23｜状态：接受（有已知限制）

## 背景与限制

- 本机 CubeMX 6.16.1-RC2、Keil MDK 5.42、AC6.23 已装；`D:\STM32Cube\Repository` 只有 F1 固件，缺 H7。
- ST 官网 `stm32cubeh7` 页面的软件下载是 JS 动态加载，无登录状态下拿不到直接 ZIP 链接。
- 本轮网络实测：GitHub **release 资产**下载被重置（`curl: (56) Recv failure`），
  但 `raw.githubusercontent.com`、`codeload.github.com`、GitHub API 可访问。
- CubeMX 自身的 `swmgr install stm32cube_h7_<ver>` 需要 `login`（UM1718 表 1 脚注），
  本轮不接触用户账号凭据。

## 备选方案

1. 用 CubeMX GUI/`swmgr` 登录下载官方包——需要账号，违反“不碰凭据”约束。
2. 从第三方站点下载完整 ZIP——来源不可信，排除。
3. 用 ST 官方 GitHub 仓库固定 tag + 固定子模块 commit 组装所需子集——本轮采用。
4. 不装 H7 包，先只做 AC6 目标文件编译——不能生成工程、不能链接，等于没推进。

## 最终决定及理由

安装 **STM32Cube_FW_H7 V1.12.1** 到 `D:\STM32Cube\Repository\STM32Cube_FW_H7_V1.12.1`：

- 内容：`package.xml`/`Release_Notes.html`/`Drivers/CMSIS/Include` 取自
  `STMicroelectronics/STM32CubeH7` tag `v1.12.1`（commit `f5c0b7a2`）；
  `Drivers/CMSIS/Device/ST/STM32H7xx` 取自 `cmsis_device_h7` commit `e8d40ae6`；
  `Drivers/STM32H7xx_HAL_Driver` 取自 `stm32h7xx_hal_driver` commit `57ed86b4`。
- 版本理由：本机 CubeMX 6.16.1 构建于 2025-12，而 H7 v1.13.0/v1.13.1 的发布时间是
  2026-02/2026-11，比 CubeMX 还新；CubeMX 数据库里引用的也是 V1.12.1。
  先让“CubeMX 生成的代码”与“HAL 包”处于同一代，避免不可解释的配置漂移。
- 校验：CubeMX 日志实测识别为 `STM32Cube FW_H7 V1.12.1`；`package.xml` SHA256
  `981A50F65BFDC39029985A4077DB34FC90F5B6B2E1E9111C06D2138F0E3D22C8`；包内 596 文件 / 62 MB。

## 代价/风险

- 这是“官方仓库按 tag 组装”，不是 ST 官网完整 ZIP 原件：缺 `Projects/`、`Middlewares/`、`Drivers/BSP/`。
  M0 不用这些；将来上 FreeRTOS/lwIP/传感器 BSP 时要按同样方式补子模块并记录 commit。
- 只支持 M0 这个用法；不要把它当成“已验证完整固件包”。
- H7 v1.13.x 暂不使用；升级路径是 CubeMX 也升级后再换包，单独换包不算升级。

## 验证方法与证据

- `records/build/cubemx/gen_m0_03.log`：`New firmware version: STM32Cube FW_H7 V1.12.1`
- `records/build/cubemx/gen_m0_03.log`：`project generate` 成功、生成 `Drivers/` + `Src/` + `MDK-ARM/`
- `records/build/2026-11-23_M0_evidence.md`：完整构建/链接/哈希

## 何时重新评估

- 网络可正常下载 ST 官网完整 ZIP 时：替换并 SHA256 复核，本 ADR 标记“替代”。
- 升级 CubeMX 时：同步评估 H7 v1.13.x 并记录新的兼容性证据。
- 需要 BSP/中间件（M2/M3/M4）时：补对应子模块并在这里追加 commit 表。
