/*
 * FreeRTOSConfig.h - M2 配置（FreeRTOS V10.3.1，ST STM32CubeH7 v1.12.1 源，ADR-0009）
 *
 * 设计要点：
 *  - SysTick 归 FreeRTOS（1 kHz tick）；HAL 时基改用 TIM7（firmware/bsp/hal_timebase_tim7.c）；
 *  - configMAX_SYSCALL_INTERRUPT_PRIORITY = 5：调用 FromISR API 的中断优先级数值必须 >= 5；
 *  - heap_4，32 KiB；任务/队列在初始化阶段创建，运行期不做动态分配；
 *  - 打开栈溢出检查（2）与任务状态查询，便于 M2 的栈水位验收。
 *
 * 注意：本文件由我们维护，不要被 CubeMX 生成的同名文件覆盖（当前 CubeMX 不生成 FreeRTOSConfig）。
 */
#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#if defined(__ICCARM__) || defined(__CC_ARM) || defined(__GNUC__)
#include <stdint.h>
extern uint32_t SystemCoreClock;
#endif

#ifndef CMSIS_device_header
#define CMSIS_device_header "stm32h7xx.h"
#endif

/* ---------------- 调度与时钟 ---------------- */
#define configUSE_PREEMPTION                    1
/* CMSIS-RTOS V2 wrapper: SysTick is handled by the FreeRTOS port in this project */
#define USE_CUSTOM_SYSTICK_HANDLER_IMPLEMENTATION 1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION 0
#define configUSE_TICKLESS_IDLE                 0
#define configCPU_CLOCK_HZ                      (SystemCoreClock)
#define configTICK_RATE_HZ                      ((TickType_t)1000)
#define configMAX_PRIORITIES                    56
#define configMINIMAL_STACK_SIZE                ((uint16_t)256)
#define configMAX_TASK_NAME_LEN                 16
#define configUSE_16_BIT_TICKS                  0
#define configIDLE_SHOULD_YIELD                 1
#define configUSE_TIME_SLICING                  1

/* ---------------- 内存 ---------------- */
#define configTOTAL_HEAP_SIZE                   ((size_t)(32 * 1024))
#define configSUPPORT_DYNAMIC_ALLOCATION        1
#define configSUPPORT_STATIC_ALLOCATION         0
#define configAPPLICATION_ALLOCATED_HEAP        0

/* ---------------- 同步/队列 ---------------- */
#define configUSE_MUTEXES                       1
#define configUSE_RECURSIVE_MUTEXES             1
#define configUSE_COUNTING_SEMAPHORES           1
#define configUSE_TASK_NOTIFICATIONS            1
#define configQUEUE_REGISTRY_SIZE               8
#define configUSE_QUEUE_SETS                    0
#define configUSE_EVENT_GROUPS                  1
#define configUSE_STREAM_BUFFERS                1

/* ---------------- 定时器 ---------------- */
#define configUSE_TIMERS                        1
#define configTIMER_TASK_PRIORITY               2
#define configTIMER_QUEUE_LENGTH                8
#define configTIMER_TASK_STACK_DEPTH            256

/* ---------------- 钩子/调试 ---------------- */
#define configUSE_IDLE_HOOK                     0
#define configUSE_TICK_HOOK                     0
#define configCHECK_FOR_STACK_OVERFLOW          2
#define configUSE_MALLOC_FAILED_HOOK            0
#define configUSE_TRACE_FACILITY                1
#define configUSE_STATS_FORMATTING_FUNCTIONS    0
#define configGENERATE_RUN_TIME_STATS           1

/*
 * T6：用 Cortex-M7 的 DWT CYCCNT 做 runtime stats 的时基（无额外定时器）。
 * 这两个函数在 firmware/app/app_rtos.c 里实现；DWT 在调度器启动时初始化。
 */
extern void rtos_run_time_init(void);
extern uint32_t rtos_run_time_get(void);
#define portCONFIGURE_TIMER_FOR_RUN_TIME_STATS() rtos_run_time_init()
#define portGET_RUN_TIME_COUNTER_VALUE()         rtos_run_time_get()
#define configUSE_NEWLIB_REENTRANT              0
#define configENABLE_BACKWARD_COMPATIBILITY     0
#define configNUM_THREAD_LOCAL_STORAGE_POINTERS 0
#define configSTACK_DEPTH_TYPE                  uint16_t
#define configMESSAGE_BUFFER_LENGTH_TYPE        size_t

/* ---------------- 中断优先级（Cortex-M7，4 位优先级） ---------------- */
#define configPRIO_BITS                         4
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY 15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY 5
#define configKERNEL_INTERRUPT_PRIORITY \
    (configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))
#define configMAX_SYSCALL_INTERRUPT_PRIORITY \
    (configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))

#define configASSERT(x) \
    if ((x) == 0) { taskDISABLE_INTERRUPTS(); for (;;) { } }

/* ---------------- API 开关（按需打开，便于 M2 健康监测/调试） ---------------- */
#define INCLUDE_vTaskPrioritySet                1
#define INCLUDE_uxTaskPriorityGet               1
#define INCLUDE_vTaskDelete                     1
#define INCLUDE_vTaskSuspend                    1
#define INCLUDE_vTaskDelay                      1
#define INCLUDE_vTaskDelayUntil                 1
#define INCLUDE_xTaskDelayUntil                 1
#define INCLUDE_xTaskGetSchedulerState          1
#define INCLUDE_xTaskGetCurrentTaskHandle       1
#define INCLUDE_xTaskGetIdleTaskHandle          1
#define INCLUDE_uxTaskGetStackHighWaterMark     1
#define INCLUDE_eTaskGetState                   1
#define INCLUDE_xTaskAbortDelay                 1
#define INCLUDE_xTaskGetHandle                  1
#define INCLUDE_xTaskResumeFromISR              1
#define INCLUDE_xSemaphoreGetMutexHolder        1
#define INCLUDE_xTimerPendFunctionCall          1

/* ---------------- 向量处理器映射（stm32h7xx_it.c 不再定义这三个） ---------------- */
#define vPortSVCHandler                         SVC_Handler
#define xPortPendSVHandler                      PendSV_Handler
#define xPortSysTickHandler                     SysTick_Handler

#endif /* FREERTOS_CONFIG_H */
