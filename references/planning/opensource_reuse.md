# 开源参考与原创工作边界
调研日2026-11-23。已保存README、GitHub API版本索引及部分示例目录。未下载整个代码库或运行第三方代码。

## 主选参考

| 来源 | 复用内容 | 必须自己完成的工作 | 许可与接入边界 |
|---|---|---|---|
| [STM32CubeH7](https://github.com/STMicroelectronics/STM32CubeH7) | HAL/LL/CMSIS、板级初始化、NUCLEO-H723ZG官方示例 | 任务与内存布局、驱动适配、事件状态机、异常恢复与测量 | 多组件许可，API显示NOASSERTION不是“没有许可”；逐组件保留LICENSE/NOTICE。当前README标v1.13.1 |
| [FreeRTOS-Kernel](https://github.com/FreeRTOS/FreeRTOS-Kernel) | 调度、任务、队列、通知和同步机制 | 任务划分、优先级、资源预算、超时边界与实测 | MIT。库是内核，不是完整传感器产品；先用与Cube/工具链兼容且可复现的版本 |
| [STMems Standard C drivers](https://github.com/STMicroelectronics/STMems_Standard_C_drivers) | 传感器寄存器访问和官方读取/FIFO/自检示例 | H723 I²C适配、超时、批量采集、时间标记、错误注入与数据质量 | BSD-3-Clause；驱动子目录常为子模块，下载ZIP不代表代码齐全 |
| [MCAP](https://github.com/foxglove/mcap) | 日志容器、C++读写库及文件检查工具 | 协议、数据源适配、多设备会话、有限队列、回放场景和测试报告 | MIT。MCAP已有录制/读写能力不能署为自研 |
| [ros2_tracing](https://github.com/ros2/ros2_tracing) | 可选ROS2消息链路跟踪与分析参考 | 自己服务内部的埋点、故障实验和解释 | Apache-2.0；Linux/LTTng，分支与ROS发行版匹配，不强行把rolling用于固定发行版 |
| [MCUboot](https://github.com/zephyrproject-rtos/mcuboot) | 可选后续升级状态机、镜像验证、模拟测试参考 | H723的Flash布局、驱动、断电验证与产品升级策略 | Apache-2.0。README列出的集成平台不等于H723+FreeRTOS开箱可用；当前不作为承诺项目 |

### 具体从哪里看

- CubeH7板级目录：[Projects/NUCLEO-H723ZG](https://github.com/STMicroelectronics/STM32CubeH7/tree/master/Projects/NUCLEO-H723ZG)。已确认存在Applications、Examples等目录，但不能宣称其中所有网络示例都适配当前工具链。
- 传感器示例：[lsm6dsv16x_STdC/examples](https://github.com/STMicroelectronics/STMems_Standard_C_drivers/tree/master/lsm6dsv16x_STdC/examples)。已确认存在read_data_polling、read_data_irq、fifo、fifo_irq、self_test等文件。先跑正确读取，再移植任务化与故障接口。
- MCAP C++：[cpp](https://github.com/foxglove/mcap/tree/main/cpp)。官方说明为header-only，LZ4/Zstd可按文档关闭；初期不压缩以减少依赖，把压缩比/CPU权衡放到后续。
- FreeRTOS中断约束：[官方Kernel Book第7章](https://github.com/FreeRTOS/FreeRTOS-Kernel-Book/blob/main/ch07.md)。理解NVIC数值与优先级方向，不照抄别的板子的配置。
- lwIP线程模型以实际引入版本的doc/rawapi.txt为准，应用线程优先通过对应线程安全API/回调机制使用，不能在多个任务任意调用raw API。
- ROS2可选安装：[Jazzy官方安装文档](https://docs.ros.org/en/jazzy/Installation/Ubuntu-Install-Debs.html)，本次主站被访问保护拦截；官方文档仓库及测试文档站可验证Ubuntu24.04 amd64/arm64配对。它是可选项，不阻塞P2核心功能。

## 版本记录

完整SHA在“开源版本索引.json”。调研快照（不是已验证构建组合）：
- FreeRTOS-Kernel main：83a45bf290024de16ca94df1f7262bcde6c82ffe
- STMems master：e2816489ff5425b2377232a8a8f43a1cbf8c7e57
- STM32CubeH7 master：4a358b8aad71369e1af744ad54e28235c578882f
- MCAP main：d330d56fe7725bd08b8e93b47480fd04f04d0553
- ros2_tracing rolling：9aa6a7fbc5a66ece424b0926661a7c29040794e7
- MCUboot main：725d63c9d5bc1bb572d802e7a768daf504186daf

开始实施时选一个可用tag/commit，通过最小构建后冻结全部依赖和编译器。不要把“追最新版”作为里程碑；不要把上面的调研main快照误认为推荐的稳定版本组合。

## 如何体现改造

| 原示例通常做到 | 你的改造 | 应展示的差异证据 |
|---|---|---|
| 阻塞读一个传感器并打印 | 中断/FIFO驱动的任务化采集与故障恢复 | 同负载CPU/延迟对比、错误注入与超时上限 |
| 单线程读数发包 | 内存受限的事件窗口和通信背压隔离 | 接收端卡顿期间采集与内存表现 |
| 调用文件库写日志 | 多设备数据质量管理与可重复异常回放 | 同输入同种子复现、错误计数与回归报告 |
| 一个正常路径demo | 有限重试、可恢复状态机和异常边界 | 已知失败案例与修复前后commit |
| 直接套原厂目录 | 可重复构建、来源清单与独立业务模块 | 新机器构建说明、第三方清单、测试入口 |

工程改造可以有价值，不必宣称全球首创。开源仓库用成熟部件解决基础问题，把你的投入集中在约束、设计取舍、故障证据和可复现性。

## 建议仓库结构（规划，尚未创建）

P1：firmware/app、firmware/drivers_adapter、firmware/protocol、third_party、tests、docs、benchmarks。
P2：src/transport、src/session、src/storage、src/replay、tests、tools、docs、benchmarks。
协议共享可以独立小目录/库，不用复制后两边各自改。P1/P2若没有独立边界，用一个仓库两个子工程更清楚；仓库数量不是简历项目数量。

## 用户仓库访问记录

已尝试用户提供的GitHub分支与Gitea仓库公开API，返回404，响应已保存为github_repo.json、github_tree.json、gitea_repo.json、gitea_branches.json。
404无法判断是私有、地址变更或不存在；不因此断言代码质量或进度。没有要求公开私人仓库，也没有把现有研究代码发送给第三方。
