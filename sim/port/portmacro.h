/*
 * Host port of FreeRTOS V7.5.3 for the simulator.
 *
 * Tasks are ucontext coroutines and only switch inside the kernel (portYIELD),
 * which is exactly what the cooperative scheduler of the firmware does
 * (configUSE_PREEMPTION = 0). There are no real interrupts: the simulated
 * ones (tick, Ethernet reception) run from the idle hook, between two tasks,
 * so critical sections are empty.
 */
#ifndef PORTMACRO_H
#define PORTMACRO_H

#include <stdint.h>

#define portCHAR        char
#define portFLOAT       float
#define portDOUBLE      double
#define portLONG        long
#define portSHORT       short
#define portSTACK_TYPE  uintptr_t
#define portBASE_TYPE   long

#if (configUSE_16_BIT_TICKS == 1)
#error "16-bit ticks are not supported by the host port"
#endif
typedef uint32_t portTickType;
#define portMAX_DELAY   ((portTickType)0xffffffff)

#define portSTACK_GROWTH    (-1)
#define portTICK_RATE_MS    ((portTickType)1000 / configTICK_RATE_HZ)
#define portBYTE_ALIGNMENT  8

void vPortYield(void);
#define portYIELD()                         vPortYield()
#define portEND_SWITCHING_ISR(xSwitch)      ((void)(xSwitch))
#define portYIELD_FROM_ISR(x)               portEND_SWITCHING_ISR(x)

#define portSET_INTERRUPT_MASK_FROM_ISR()       0
#define portCLEAR_INTERRUPT_MASK_FROM_ISR(x)    ((void)(x))
#define portDISABLE_INTERRUPTS()
#define portENABLE_INTERRUPTS()
#define portENTER_CRITICAL()
#define portEXIT_CRITICAL()
#define portNOP()

#define portTASK_FUNCTION_PROTO(vFunction, pvParameters) void vFunction(void *pvParameters)
#define portTASK_FUNCTION(vFunction, pvParameters)       void vFunction(void *pvParameters)

#endif /* PORTMACRO_H */
