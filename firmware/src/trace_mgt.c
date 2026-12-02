/*
 * Description: trace management using UART
 * Created on : 30 sept. 2013
 * Author     : VP
 */
#ifdef __USE_CMSIS
#include "LPC17xx.h"
#endif
#include <stdlib.h>
#include <stdint.h>
//#include <traces_ref.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "uart.h"
#include "trace_mgt.h"

#if configHEPIA_TRACING
#if configUSE_IDLE_HOOK==0
/* Description: write a trace to a memory buffer. Note that this function is
 *              automatically called by FreeRTOS in privileged mode.
 *
 * Parameters: trace_id: trace ID. Usually the task number in FreeRTOS.
 *             val: 1 if task becomes active, 0 otherwise
 */
void write_trace(uint8_t trace_id, short val)
{
	write_trace_ref(trace_id, val);
}

#else




void write_trace(uint8_t sig_idx, bool val)
{

}


void vApplicationIdleHook( void )
{

}
#endif
#endif
