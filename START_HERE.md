# 新窗口开始步骤
1. 把新AI窗口的工作目录设为 D:\Embedded\Projects\H723_EventRecorder。
2. 按顺序阅读AGENTS.md、AI_HANDOFF.md、records/STATUS.md、docs/ENVIRONMENT.md、docs/FIRST_SESSION.md。
3. 本轮只推进M0：补齐H7依赖、建立可编译最小工程、验证下载调试/LED/日志。当前无需购买传感器板。
4. 结束前更新STATUS和本次session记录，保留失败/未验证项。
5. 前期规划在references/planning，不重复做整轮求职调研。

## 可以复制给新AI的任务
请以 D:\Embedded\Projects\H723_EventRecorder 为工作目录，先阅读 AGENTS.md、AI_HANDOFF.md、records/STATUS.md、docs/ENVIRONMENT.md 和 docs/FIRST_SESSION.md。沿用已核验环境，开始M0最小工程阶段，逐项补齐H7固件和器件支持、验证构建与调试。优先CubeMX + Keil + Arm Compiler 6，不同时改用多套工具链。只做当前里程碑，缺实物连接时继续完成不依赖硬件的部分。每次把实际改动、命令、结果、证据和下一步写入records，更新STATUS。不要把模拟、编译通过、烧录成功和实物验收混为一谈；先识别板上原有程序是否需要保留，再覆盖固件。不要改动其他项目或清理系统。

上面是你可以在新窗口发出的实施任务，不代表当前已经完成这些操作。
