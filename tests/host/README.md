# 主机侧测试

用 MinGW gcc 编译 `firmware/app|protocol|bsp` 下**不依赖 HAL 的纯 C 模块**，在 PC 上快速验证逻辑
（环形缓存、窗口状态机、CRC、帧解析等），不占用板子、不依赖 Keil。

- 运行：`tests\host\run_tests.cmd`（在项目根或任意目录）
- 输出：`tests\host\build\`（已 gitignore）
- 依赖：`D:\MinGW\...\mingw64\bin\gcc.exe`（找不到时回退到 PATH 里的 `gcc`）

当前测试（T0）：
- `test_smoke.c`：验证纯 C 模块能编译、链接、运行，并打印 M1 配置常量。

后续（T1+）会把 `ring_buffer` / `event_window` / `crc32` / `frame` 的单元测试加到这里；
测试失败时命令返回非 0，便于脚本/CI 判断。
