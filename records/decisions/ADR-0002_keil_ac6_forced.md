# ADR-0002：CubeMX 生成 MDK 工程后强制切到 Arm Compiler 6（脚本补丁）

日期：2026-11-23｜状态：接受（有维护成本）

## 背景与限制

- CubeMX 6.16.1 的 MDK-ARM 生成器只写 AC5 配置：`M0_Bringup.uvprojx` 里没有 `<uAC6>` 节点，
  uVision 按默认当 AC5 处理。
- 本机 AC5（`V5.06 update 7`）没有可用许可：首次构建日志出现 23 个
  `Error: C9555E: Failed to check out a license`（`feature: compiler5`），目标未生成。
- AC6.23（`armclang.exe`，`D:\Keil_v5\ARM\ARMCLANG\bin`）可用，MDK Plus 许可下 `armclang --version` 正常。
- CubeMX 命令行 `project compiler` 对 MDK-ARM 直接回答
  `This toolchain does not have multiple compiler/linker to choose from`（实测，见 `records/build/cubemx/`），
  即无法让 CubeMX 直接生成 AC6 工程。

## 备选方案

1. 申请/破解 AC5 许可——违反“使用合法可用工具、不通过破解补齐环境”，排除。
2. 每次生成后在 Keil GUI 里手动切 AC6——不可脚本化、易忘、不可复现，只作为补救。
3. 换工具链（CubeIDE / GCC / CMake）——本轮没有真实兼容性阻塞（AC6 可用），按约束优先沿用 Keil 路线。
4. 对 `.uvprojx` 做幂等文本补丁：每个 `<Target>` 的 `<ToolsetName>ARM-ADS</ToolsetName>` 后插入
   `<uAC6>1</uAC6>`——本轮采用。

## 最终决定及理由

- 工具脚本：`tools/set_ac6.ps1`（幂等；UTF-8 **无 BOM** 写回）。
- 构建入口：`tools/build_m0.cmd` 每次先跑补丁再 `UV4 -r`，所以正常构建不需要人记这一步。
- 生成物 `firmware/M0_Bringup/MDK-ARM/M0_Bringup.uvprojx` 已打补丁并纳入版本管理；
  即使不跑脚本，仓库里的工程也是 AC6。

## 代价/风险

- **CubeMX 重新生成工程会覆盖 uvprojx，补丁丢失**。必须走 `tools\build_m0.cmd`（自动补），
  或手动跑一次 `set_ac6.ps1`。这一点写进了 `firmware/README.md` 和 `docs/BUILD.md`。
- 写文件必须无 BOM：实测带 BOM 时 `UV4` 返回 15 且不产日志（“Error reading project file”）。
- 该补丁依赖 Keil uvprojx 格式（`<uAC6>`），Keil 大版本升级时要复核。

## 验证方法与证据

- 补丁前：`*** Using Compiler 'V5.06 update 7 (build 960)'` + 23 个 C9555E 许可错误。
- 补丁后：`*** Using Compiler 'V6.23', folder: 'D:\Keil_v5\ARM\ARMCLANG\Bin'`，
  `0 Error(s), 0 Warning(s)`，`UV4 exit code = 0`。
- 证据：`records/build/2026-11-23_m0_build.log`、`records/build/2026-11-23_M0_evidence.md`

## 何时重新评估

- CubeMX 新版本原生支持 MDK-ARM + AC6 时，删掉补丁步骤。
- 团队/环境统一到 CMake + GCC 或 CubeIDE 时，另立 ADR 评估，不在 M0 阶段并行维护两套工程。

## 附注（2026-11-23 工程改名后）

本文正文里的 `M0_Bringup.uvprojx` / `tools/build_m0.cmd` 是当时的名字。同日工程改名为
`firmware/h723_event_recorder`，构建脚本改名为 `tools/build_firmware.cmd`（见 ADR-0005）。
AC6 补丁的机制、验证证据和结论**不变**；改名后 rebuild 仍显示 `Using Compiler 'V6.23'`。
