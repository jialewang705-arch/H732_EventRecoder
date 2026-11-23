# 板卡与连接核验
当前未检测到ST-LINK；用户拥有NUCLEO-H723ZG，但实物修订、跳帽、是否改焊未核实。

记录下列信息到records/sessions和hardware/photos：
- 板正反面型号/PCB修订、ST-LINK部分是否完整、旧项目固件保留需求。
- 数据线型号与ST-LINK USB端口；区分板上OTG USB。
- 供电和跳帽按当前板修订与UM2407检查；先3.3V逻辑，不混接外部5V或多路供电。
- 设备管理器中的调试器及VCP名称；COM3/COM4目前为蓝牙端口。
- 基础LED/按钮/串口引脚用手册与实际CubeMX板定义核对，未连板不填写“实测通过”。

后续IKS4A1接线详见references/planning/hardware_bom_review.md：
D14/D15 I²C方案可避免为A4/A5改焊桥；H723 Zio已有母座可接公针。Morpho可能未装，不能把空焊孔当排针。
本轮不需要购买扩展板即可推进M0–M3（M3需网线/电脑网口）。
测量波形时记录探头接地与信号点；仅在确认不短路时连接仪器。
