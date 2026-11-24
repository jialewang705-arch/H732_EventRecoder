# M1-T2 测量记录：环形缓存（2026-11-24 20:00）

固件：T2 版本（`BOOT … M1 fw=0.3.0`），hex SHA256
`A8A77DC969E98146F1CA6118485D9925E6C8843CF89818D8301D923F0E48FEB7`。
板卡：NUCLEO-H723ZG；VCP=COM5 @115200 8N1；烧录日志 `../../build/2026-11-24_m1t2_flash.log`。

## 文件

| 文件 | 内容 |
|---|---|
| `ring_selftest_capture.txt` | 跨复位串口采集：BOOT 横幅 + `RINGSELFTEST` 自检结果 + 心跳时间戳 |

## 板上自检结果（两次复位一致）

```
BOOT H723_EventRecorder M1 fw=0.3.0 boot=0x65020007 bk=1 tbclk=96000000 tb_rc=0
RINGSELFTEST cap=4096 prod=5000 ovw=904 cnt=4096 max=4096 lo=905 hi=5000 ok=1
```

对照预期（灌入 5000 条、容量 4096）：
- `prod=5000`：累计写入 5000 条；
- `ovw=904`：5000 − 4096 = 904 次覆盖最旧；
- `cnt=4096`、`max=4096`：环已满、高水位达到容量；
- `lo=905`、`hi=5000`：仍可读取的序号范围 = [905, 5000]；
- `ok=1`：按序号读取被覆盖的 904（失败）、905/5000（成功且内容和时间戳正确）等断言全部通过。

## RAM 占用（map 摘录）

```
s_ring_storage  0x24000138  Data  98304  app_m1.o(.bss.s_ring_storage)
0x24000138  -  0x00018000  Zero  RW  .bss.s_ring_storage
RW_IRAM2  (Exec base: 0x24000000) Size: 0x00018740 (100,160 B)  Max: 0x00050000 (320 KiB)
```

即 96 KiB 环确实落在 AXI SRAM，占用总 ZI 的绝大部分；剩余 AXI SRAM 约 220 KiB 可供后续窗口缓冲/栈。

## 限制

- 自检一次性写入 5000 条（含 904 次覆盖），是 T2 诊断代码；T3 接真实采样后改为可选。
- 未测“真实并发”场景（ISR 写 + 主循环读同时进行），T3/T4 会自然覆盖，届时补测。
