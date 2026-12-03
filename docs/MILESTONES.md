# 分阶段实施
默认每周约15h。下表工时是初步估计，实际以会话记录修正；前期总体450h计划见references/planning/roadmap_and_resume.md。

| 阶段 | 内容 | 可用硬件 | 闸门 |
|---|---|---|---|
| M0 环境与最小固件 | 补H7依赖，生成/构建/链接，LED/串口/断点 | H723 | FIRST_SESSION全部必要项有证据 |
| M1 软件事件窗口 | 定时器/软件数据源、序号、固定缓存、按钮触发前后窗口、基础协议 | H723 | 可重复输入、覆盖规则清晰、目标与实测区分 |
| M2 RTOS分工 | 采集/处理/输出/健康任务，队列/通知，超时与栈水位 | H723 | 慢消费者不拖死采集，资源占用有界 |
| M3 以太网与缓存一致性 | 板载RJ45、lwIP、DMA内存、断连与恢复 | H723+网线，电脑需网口 | 断网/限速可解释，保存map/日志/抓包 |
| M4 单传感器 | IKS4A1主IMU、WHO_AM_I、自检、DRDY/FIFO、单位/量程 | H723+IKS4A1 | 真实采集与synthetic分开，基本完整性/超时检查 |
| M5 工程质量 | 故障注入、长运行、基线对比、报告 | 前述设备 | 至少一个真实定位修复案例 |
| M6 可选增强 | 第二IMU、时间映射、独立主机工具深化 | 视需要 | 主线稳定、没有挤掉验证与面试 |

先用板载按钮触发事件，不等扩展板到货才写核心逻辑。M1软件源不用于声称真实传感器性能。
RTOS、Ethernet调试若同时失败很难定位，所以分阶段引入。
正式求职作品集计划2027年6月20日前具备可演示版本；不足时删双IMU/ROS/OTA，保留质量验证。

## 完成状态

- M0：**完成**（tag `m0`）
- M1：**完成**（tag `m1`，2026-11-25；验收 `records/acceptance/2026-11-25_M1_acceptance.md`）
- M2：**完成**（tag `m2`，2026-11-25；验收 `records/acceptance/2026-11-25_M2_acceptance.md`，
  归档 `records/releases/M2_2026-11-25/`；A5 超时未验证、ISSUE-0007 待查）
- M3：**完成**（tag `m3`，2026-11-28；验收 `records/acceptance/2026-11-28_M3_acceptance.md`，
  归档 `records/releases/M3_2026-11-28/`；A1–A8 PASS，DWT 指标保留观察）
- M4：**完成**（tag `m4`，2026-12-03；IMU660RC/LSM6DSV16XTR，协议 v2 UART/TCP；
  验收 `records/acceptance/2026-12-03_M4_acceptance.md`，
  归档 `records/releases/M4_2026-12-03/`，hex SHA256 `3074A455…E59C`；
  A1–A8 PASS，A5 FIFO=N/A stretch；未标定）
- M5：**验收 PASS**（2026-12-04；tag `m5` 待用户确认）：
  ISSUE-0011 关闭（soak 串口 drain）；30 min 30/30、0 队列丢/0 读错；
  故障注入矩阵 PASS；synthetic CPU 8%/real 42% 基线；
  验收 `records/acceptance/2026-12-04_M5_acceptance.md`、`docs/M5_PLAN.md`
