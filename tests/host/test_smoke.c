/**
 * @file    test_smoke.c
 * @brief   M1-T0 主机冒烟测试：验证纯 C 模块能在主机编译/链接/运行。
 *
 * 不依赖 HAL/硬件；后续任务会把 ring/window/frame 等单测加到同目录。
 */
#include <stdio.h>
#include "app_m1.h"

int main(void)
{
    if (app_m1_version() == 0u) {
        fprintf(stderr, "FAIL: app_m1_version() returned 0\n");
        return 1;
    }
    app_m1_init();
    (void)app_m1_poll(0ULL);

    printf("OK smoke: app_m1 version=0x%08lX rate=%uHz pre=%ums post=%ums ring=%u\n",
           (unsigned long)app_m1_version(),
           (unsigned)APP_M1_SYNTH_RATE_HZ,
           (unsigned)APP_M1_PRE_MS,
           (unsigned)APP_M1_POST_MS,
           (unsigned)APP_M1_RING_CAPACITY);
    return 0;
}
