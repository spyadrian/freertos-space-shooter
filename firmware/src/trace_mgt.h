/*
 * Description: trace management using UART
 * Created on : 30 sept. 2013
 * Author     : VP
 */
#ifndef TRACE_MGT_H_
#define TRACE_MGT_H_

#include <stdio.h>
#include <stdbool.h>

void write_trace(uint8_t sig_idx, bool val);

typedef struct {
	uint8_t synchro;
	uint32_t sig_and_time;  /* bit 0 gives signal activation (0 or 1), 5:1 signal ID, 31:6 time ticks of 5 us */
} trace_t;

#endif
