/*
 * Minimal <sys/time.h> shim for Arm Compiler 6 (armclang).
 *
 * ST's lwIP system/arch/cc.h takes the __GNUC__ branch and includes <sys/time.h>,
 * which armclang does not provide. This shim is on the include path via ../../net
 * and only supplies the struct lwIP's headers need.
 */
#ifndef NET_SYS_TIME_H
#define NET_SYS_TIME_H

#include <stdint.h>

struct timeval
{
    int32_t tv_sec;
    int32_t tv_usec;
};

#endif /* NET_SYS_TIME_H */
