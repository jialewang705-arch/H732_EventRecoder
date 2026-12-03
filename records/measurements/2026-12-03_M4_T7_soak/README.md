# M4-T7 30 min 长稳（**未完成**：约 24 min 时板子断连）

## 结果

- 30 min 真实源 + 每 60 s 触发一帧 TCP v2；
- 已收到并校验 **24 帧**（frame_00..frame_23），全部：
  - version=2、960 条；
  - CRC/seq/ts、real_imu/meta 通过；
  - 速率 240.15–240.29 Hz；
  - 加速度幅值 1001.07–1001.37 mg；
  - 陀螺均值约 -0.36/-0.15/-0.20 dps（未标定）。
- 第 25 次触发前，主机同时丢失 **COM5 / ST-LINK / Ethernet**：
  - `m4_t7_soak.py` 在 `ser.write(b"T")` 抛 `PermissionError(13)`；
  - `pyocd list` 无调试探针，Ethernet 适配器 `Disconnected`，ping 192.168.1.50 全丢；
  - 看起来是板子 USB/供电/连接被断开，不是固件崩溃（断连前 24 帧全部正常）。

**因此不能算 30 min 连续通过**；需要板子重新连接后重跑完整 30 min。

## 已有数据

- `frames/frame_00.bin` … `frame_23.bin`：24 个完整 v2 帧；
- `partial_report.json`：逐帧统计；
- 24 帧全部 CRC/seq/ts 通过，可作为“23–24 min 稳定性”证据，但不替代 30 min。

## 待办

1. 重新连接 NUCLEO USB（ST-LINK）和 USB Ethernet；
2. 确认 COM5、ping 192.168.1.50、`net L=1`；
3. 保持板子供电/线缆不动，重跑 `m4_t7_soak.py --duration 1800 --interval 60`；
4. 30 帧全部通过后才算 T7 长稳通过。
