/*
 * FreeRTOS configuration of the simulator.
 *
 * Same scheduling settings as firmware/src/FreeRTOSConfig.h (cooperative,
 * 5 priorities, 1 kHz tick, same stack size constant). Differences:
 * - configUSE_IDLE_HOOK = 1: the idle hook drives the simulated clock;
 * - INCLUDE_xTaskGetCurrentTaskHandle = 1: needed by the host port;
 * - no Cortex-M interrupt priority settings.
 */
#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#include <assert.h>

#define configUSE_PREEMPTION            0
#define configMAX_PRIORITIES            ((unsigned portBASE_TYPE)5)
#define configUSE_TICK_HOOK             0
#define configCPU_CLOCK_HZ              ((unsigned long)100000000)
#define configTICK_RATE_HZ              ((portTickType)1000)
#define configMINIMAL_STACK_SIZE        ((unsigned short)300)
#define configTOTAL_HEAP_SIZE           ((size_t)(20 * 1024))
#define configMAX_TASK_NAME_LEN         (12)
#define configUSE_TRACE_FACILITY        0
#define configUSE_16_BIT_TICKS          0
#define configIDLE_SHOULD_YIELD         0
#define configUSE_CO_ROUTINES           0
#define configUSE_MUTEXES               0
#define configUSE_IDLE_HOOK             1
#define configUSE_TICKLESS_IDLE         0
#define configMAX_CO_ROUTINE_PRIORITIES (2)
#define configUSE_COUNTING_SEMAPHORES   1
#define configUSE_ALTERNATIVE_API       0
#define configCHECK_FOR_STACK_OVERFLOW  0
#define configUSE_RECURSIVE_MUTEXES     0
#define configQUEUE_REGISTRY_SIZE       0
#define configGENERATE_RUN_TIME_STATS   0
#define configUSE_PORT_OPTIMISED_TASK_SELECTION 0

#define INCLUDE_vTaskPrioritySet            1
#define INCLUDE_uxTaskPriorityGet           1
#define INCLUDE_vTaskDelete                 0
#define INCLUDE_vTaskCleanUpResources       0
#define INCLUDE_vTaskSuspend                0
#define INCLUDE_vTaskDelayUntil             1
#define INCLUDE_vTaskDelay                  1
#define INCLUDE_uxTaskGetStackHighWaterMark 1
#define INCLUDE_xTaskGetCurrentTaskHandle   1

#define configASSERT(x) assert(x)

#endif /* FREERTOS_CONFIG_H */
