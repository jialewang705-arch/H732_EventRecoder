/*
 * timebase_math.c
 *
 * timebase_math.h 只有 inline 函数；这里提供一个编译单元，保证头文件在
 * 主机 (MinGW) 和目标 (AC6, -Werror) 下都被真正编译检查到，并给主机测试
 * 提供链接锚点。
 */
#include "timebase_math.h"

uint64_t timebase_math_anchor(void)
{
    return timebase_compose(0u, 0u);
}
