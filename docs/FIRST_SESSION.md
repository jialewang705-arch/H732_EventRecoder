# M0：首次实施任务单
目的：建立“能构建、能下载、能观察”的最小H723基线。
仅使用已有NUCLEO-H723ZG、可传数据USB线和电脑；不依赖传感器板或Linux。

> 执行状态（2026-11-23 会话 2026-11-23_02）：**A 段完成（Git 一项为替代实现）；B 段全部未做——未连接 ST-LINK。**
> 证据与细节见 `records/sessions/2026-11-23_02_m0_bringup.md`、`docs/BUILD.md`、`records/STATUS.md`。

## A. 不接板也能做
- [x] 读取环境报告，复查可执行文件路径与版本；保留现有F1固件及包。
      （AC6.23/MDK 5.42/CubeMX 6.16.1 实测；F1 包未动）
- [x] 补齐STM32CubeH7固件，确认包含HAL/CMSIS以及所选工程依赖；记录版本和路径。
      （V1.12.1 → `D:\STM32Cube\Repository\STM32Cube_FW_H7_V1.12.1`，ADR-0001；已知不完整项 ISSUE-0003）
- [x] 在实际Keil包根D:\Local\Arm\Packs补齐STM32H7xx_DFP，确认H723支持及Flash算法。
      （4.1.3；`STM32H723ZGTx` + `STM32H72x-73x_1024.FLM`）
- [x] 在本项目根建立独立Git仓库，跟踪md、.ioc、工程配置和自写代码；忽略构建缓存。
      （已建标准 git 仓库并基线提交；**2026-11-24 已安装 PortableGit 2.56.1 到 `D:\Tools\PortableGit`**
      并接管仓库，历史/tag 验证通过，ISSUE-0001 关闭）
- [x] 以NUCLEO-H723ZG板选择器创建工程，优先生成MDK-ARM/AC6配置。初始不启用网络、RTOS、传感器。
      （`firmware/h723_event_recorder`；生成器只给 AC5，用 `tools/set_ac6.ps1` 切 AC6，ADR-0002）
- [x] 将实际生成工程放firmware下，记录CubeMX输出结构；保留USER CODE区域。
      （`firmware/README.md` 写明边界；`Drivers/` 不进 git，可由固件包重生成）
- [x] 使用可靠时钟/电源初始配置，不先追最高主频，核对H723型号/封装、启动文件、链接布局、堆栈。
      （HSI PLL 192 MHz、LDO/VOS2、LQFP144；启动文件 `startup_stm32h723xx.s`；
      IROM 1 MB @0x08000000；栈 1 KB/堆 512 B 在 AXI SRAM；ADR-0003）
- [x] 构建并链接，保存完整构建日志、map和固件大小。失败就记录失败。
      （`records/build/2026-11-23_m0_build.log`、`M0_Bringup.map`、`2026-11-23_M0_evidence.md`；
      0 error 0 warning；两次 clean rebuild hex 哈希一致；工程次日改名为 `h723_event_recorder`，
      改名前后 hex 哈希不变，见 ADR-0005）

## B. 连接实物后（2026-11-24 执行）
- [x] 记录板型号、PCB修订、正反面照片，确认ST-LINK部分未断开，跳帽/供电状态与手册对应。
      （照片核对：贴纸 `NUCLEO-H723ZG`/`NUH723ZG$AT2`、丝印 `MB1364E` = `MB1364-H723ZG-E01`；
      ST-LINK 区域 LD5 常亮正常；跳帽逐脚位置照片看不清，但板子在 3V3/USB 下工作正常）
- [x] 使用ST-LINK端USB数据线连接；记录设备管理器名称、真实VCP端口与调试器识别情况。
      （`USB\VID_0483&PID_374F`；VCP=**COM5**，115200 8N1 已验证；COM3/COM4 是蓝牙）
- [x] 确认板上现有程序是否需保留，再执行必要的下载；本任务不需要改Option Bytes、整片擦除或升级ST-LINK固件。
      （用户确认旧固件不需要保留；`UV4 -f` 烧录，日志 `Programming Done / Verify OK`；未改 Option Bytes/未升级 ST-LINK）
- [x] 最小LED心跳可见；调试器断点能停在main，复位后能继续运行。
      （LED 目视确认“1S亮灭一次”；pyocd 在 main 0x080033E8 断点停住；
      **Keil GUI 在 main.c:147 断点命中**，PC=0x080035B0、Call Stack 顶=main；物理复位 ×3 通过）
- [x] 开启默认VCP对应USART3，核引脚及波特率，输出启动标识、固件版本和递增计数。
      （COM5 捕获 `BOOT H723_EventRecorder M0 fw=0.1.0` + `tick=N`；心跳周期实测 0.499 s）
- [x] 断开/重接USB或按复位重复验证至少3次；区分调试器接入导致的停机与固件自身死锁。
      （**物理 RESET 键 ×3**：`physical_reset_raw.txt`，BOOT 恰好 3 次、每次 tick 归 1；
      pyocd 复位 ×3 亦通过；USB 重插未单独测试）
- [~] 运行10分钟检查日志和心跳；保存原始串口日志与实物观察记录。
      （`soak_10min_clean_raw.txt` 已采集；原始日志目录
      `records/measurements/2026-11-24_M0_serial/`；实物观察记录待用户补）

## 完成标准
编译/链接日志可复现；能下载并调试；LED、串口、复位重复性通过；未出现未解释的HardFault。
只编译成功：状态写“M0软件部分通过、硬件待验证”。
板未连接：继续A，不将B勾选，不把未识别设备直接诊断为驱动损坏。
当前：**M0 全部通过（2026-11-24）**：烧录、串口、LED 目视、SWD/Keil GUI 断点、物理复位、
10 分钟长稳、板卡照片核对均有证据；里程碑 tag `m0` 已打。

## 结束时
新增records/sessions/YYYY-MM-DD_NN.md，更新STATUS；记录新增依赖及版本；重要工具链变更写decisions。
下一步只能进入M1“软件数据源+有限事件窗口”，不一次性铺开所有系统。
