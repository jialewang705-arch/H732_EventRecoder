# ADR-0005：把主线工程从 M0_Bringup 改名为 h723_event_recorder（提前执行，含二进制一致性验证）

日期：2026-11-23｜状态：接受｜替代 ADR-0004 中"到 M1 再决定改名"的待定项

## 背景与限制

- ADR-0004 记录了两个待定项：工程是否长期沿用 `M0_Bringup` 这个名字；以及"到 M1 再决定改名"。
- 用户决定：**现在就为可读性付费**，一次性改名，避免名字里带里程碑编号（`M0`）延续到 M1–M6。
- 约束：改名必须**不改变固件行为**；要有可验证的证据，而不是"看起来没问题"。
- 已有资产：M0 构建基线（hex SHA256 `368D4383…F811`）、git tag `m0-build-only`、release 归档
  `records/releases/M0_2026-11-23/`。这些必须保持历史有效，不能改写。

## 备选方案

1. 保持 `M0_Bringup`（零成本，但名字与里程碑耦合，以后每看一次都要解释）。
2. 改名但只改目录名，不动 `.ioc`/uvprojx 的内部 ProjectName（半成品：CubeMX/Keil 里仍显示旧名，
   重建时可能把旧名写回，**不采用**）。
3. 完整改名：目录 + `.ioc` 文件名与 `ProjectManager.ProjectName` + Keil 工程/目标/输出名 +
   DebugConfig 文件名 + 工具脚本/文档引用；随后用 CubeMX 重新生成并重新构建，用**二进制哈希**验证
   ——本轮采用。

## 最终决定及理由

- 新名称：`firmware/h723_event_recorder`（项目/目标/输出同名；长期主线工程名）。
- 改动范围：
  - 目录 `firmware/M0_Bringup` → `firmware/h723_event_recorder`
  - `M0_Bringup.ioc` → `h723_event_recorder.ioc`（`ProjectManager.ProjectName/ProjectFileName` 同步）
  - `MDK-ARM/M0_Bringup.uvprojx|uvoptx` → `h723_event_recorder.uvprojx|uvoptx`
    （`<TargetName>/<OutputName>/<OutputDirectory>/<ListingPath>/<targetInfo>` 同步）
  - `MDK-ARM/DebugConfig/M0_Bringup_STM32H723ZGTx_1.0.2.dbgconf` → `h723_event_recorder_…dbgconf`
  - 工具：`tools/build_m0.cmd` → `tools/build_firmware.cmd`；`tools/cubemx_gen_m0.txt` → `tools/cubemx_gen.txt`
  - 文档/记录中的**现行路径**；历史日志、M0 归档、ADR 正文保持原名（历史事实不改写，只在文末加注）
- 代码与配置**内容不变**：`Src/`、`Inc/`、`.ioc` 的功能参数（时钟/引脚/USART3/LED）一个字节都没改。
- 流程：移动+改名 → 文件内名称替换 → CubeMX `config load` 新 `.ioc` + `project generate`
  （让工具链按新名重写工程文件）→ `tools/build_firmware.cmd` 全量 rebuild → 比对哈希。

## 验证方法与证据（关键）

| 检查项 | 结果 |
|---|---|
| 生成的源文件是否与改名前一字节不差 | ✅ `Src/main.c`、`stm32h7xx_hal_msp.c`、`stm32h7xx_it.c`、`Inc/main.h`、`Inc/stm32h7xx_hal_conf.h`、`startup_stm32h723xx.s` 的 SHA256 全部相同 |
| 尺寸 | ✅ Code 13,298 B / RO 822 B / RW 16 B / ZI 1,792 B（与改名前一模一样） |
| **固件二进制** | ✅ **hex SHA256 `368D438349E9955DCEDF813A901702FB1286F87D6BCBDC79FAE8C4845E1FD811`，与改名前一字节不差** |
| `.map` 哈希 | ⚠️ 由 `C2807771…` 变为 `FAA631E6…`（map 会记录工程/对象路径名，属预期；链接布局与尺寸不变） |
| `.axf` 哈希/大小 | ⚠️ 由 191,532 B/`6C4C1077…` 变为 191,684 B/`845DE04B…`（DWARF 调试信息里含新路径名，属预期） |
| 构建日志 | `records/build/2026-11-23_rename_rebuild.log`（重命名后 rebuild：0 error 0 warning） |
| AC6 是否保留 | CubeMX 重新生成后 uvprojx 仍含 `<uAC6>1</uAC6>`（实测；但 `build_firmware.cmd` 仍每次幂等检查） |

**结论口径**：改名是"纯命名重构"——**固件二进制不变**；map/axf 的哈希变化只来自路径/调试信息，
不是功能变化。没有实物验证，因此仍然只是"主机侧构建通过"，不改变 M0 未完成硬件验收的状态。

## 代价/风险

- 历史 tag `m0-build-only` 指向改名前的目录结构（旧路径 `firmware/M0_Bringup`、旧脚本 `build_m0.cmd`）。
  该 tag 仍可 checkout 重建；它代表"改名前的 M0 构建基线"。新提交不复用旧 tag。
- 历史证据文件（`records/build/*.log`、`records/releases/M0_2026-11-23/M0_Bringup.*`、session 正文）
  保留旧名以免伪造历史；后续在正文/文末注明"工程已改名，见 ADR-0005"。
- 任何外部快捷方式/书签/脚本若还指向 `M0_Bringup` 路径会失效，需要更新（本仓库内已全部更新）。
- 重新生成工程时若 CubeMX 行为变化（例如未来不再保留 uAC6），`build_firmware.cmd` 仍会补上。

## 何时重新评估

- 不需要再改名；若未来真的要并行维护第二套固件，按 ADR-0004 的例外条款处理。
- 若后续引入语义化版本号（v0.1.0…），工程目录名保持不变，只增加 release tag。
