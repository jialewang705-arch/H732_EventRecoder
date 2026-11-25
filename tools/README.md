# 工具目录

放"可重复构建/检查入口"和依赖版本说明。当前包含：

| 文件 | 作用 |
|---|---|
| `build_firmware.cmd` | 一条命令构建：`setup_freertos.ps1`（确保 FreeRTOS 源码）→ `sync_keil_sources.ps1` 注入自定义源码 → `set_ac6.ps1` 切 AC6 → `UV4 -r` 全量 rebuild，日志写 `records/build/firmware_build.log` |
| `setup_freertos.ps1` | M2 起：从 `D:\STM32Cube\Repository\STM32Cube_FW_H7_V1.12.1` 复制 `Middlewares/Third_Party/FreeRTOS` 到工程（gitignore，可重建；来源/版本见 ADR-0009） |
| `set_ac6.ps1` | 给 MDK 工程每个 Target 加 `<uAC6>1</uAC6>`（幂等、UTF-8 无 BOM）。CubeMX 重新生成工程后需要 |
| `sync_keil_sources.ps1` / `.cmd` | 按 `tools/keil_sources.json` 幂等注入自定义源码组与 include 路径（含 FreeRTOS）；会校验 XML 合法、无 BOM 写回。注意：uvprojx 有多个 `<IncludePath>`，只改含 `../Inc` 的编译器那个 |
| `keil_sources.json` | 上面脚本的清单：组名、源文件（相对 MDK-ARM 路径）、include 路径 |
| `cubemx_gen.txt` | CubeMX 无界面生成脚本（`config load` 项目 `.ioc` + `project generate`） |
| `m0_target_check.py` | **验证用**（pyocd）：复位后断点停在 main、采样 GPIOB_ODR 判断 PB0 是否翻转、确认核心恢复运行。不参与构建/烧录 |
| `../tests/host/run_tests.cmd` | 主机侧纯 C 单元测试（MinGW gcc），不占板子；产物在 `tests/host/build/`（gitignore） |

注意：
- 本机 PowerShell 5.1 有执行策略限制；`.ps1` 用
  `powershell -NoProfile -ExecutionPolicy Bypass -File ...` 调用（`build_firmware.cmd` 已这样封装）。
- `m0_target_check.py` 依赖 `pyocd` 与 `pyelftools`（DSH 运行时 Python 已装，见 ADR-0006）。
  其它机器需 `pip install pyocd pyelftools`；它不是构建依赖，只用于采集可复核的硬件证据。
- 命令中使用明确工作目录（脚本里是绝对路径 + `%~dp0..`），不要硬编码 Codex/DSH 临时运行时作为项目永久依赖。
- 构建/烧录主流程始终是 CubeMX + Keil + Arm Compiler 6；pyocd 只做验收辅助。
