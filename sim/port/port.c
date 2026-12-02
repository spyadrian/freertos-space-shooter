/*
 * Host port of FreeRTOS V7.5.3: each task is a ucontext coroutine.
 *
 * The kernel (tasks.c, queue.c, list.c from firmware/FreeRTOS_src) is used
 * unmodified. It keeps whatever pxPortInitialiseStack() returns in the first
 * field of the task control block (pxTopOfStack); here that is a pointer to
 * the task's host context, which has its own host-sized stack.
 */
#include <stdio.h>
#include <stdlib.h>
#include <ucontext.h>

#include "FreeRTOS.h"
#include "task.h"

#define HOST_STACK_SIZE (256 * 1024)

typedef struct {
    ucontext_t uc;
    pdTASK_CODE code;
    void *param;
} host_ctx_t;

/* pxTopOfStack is the first member of the (private) TCB */
#define CTX_OF(task) (*(host_ctx_t **)(task))

static ucontext_t scheduler_caller;

static void task_entry(void)
{
    host_ctx_t *ctx = CTX_OF(xTaskGetCurrentTaskHandle());

    ctx->code(ctx->param);
    fprintf(stderr, "sim: a task returned from its function, which FreeRTOS does not allow\n");
    abort();
}

portSTACK_TYPE *pxPortInitialiseStack(portSTACK_TYPE *pxTopOfStack, pdTASK_CODE pxCode, void *pvParameters)
{
    (void)pxTopOfStack;
    host_ctx_t *ctx = calloc(1, sizeof(*ctx));
    void *stack = malloc(HOST_STACK_SIZE);

    if (ctx == NULL || stack == NULL || getcontext(&ctx->uc) != 0) {
        fprintf(stderr, "sim: cannot create task context\n");
        abort();
    }
    ctx->uc.uc_stack.ss_sp = stack;
    ctx->uc.uc_stack.ss_size = HOST_STACK_SIZE;
    ctx->uc.uc_link = NULL;
    ctx->code = pxCode;
    ctx->param = pvParameters;
    makecontext(&ctx->uc, task_entry, 0);

    return (portSTACK_TYPE *)ctx;
}

void vPortYield(void)
{
    host_ctx_t *from = CTX_OF(xTaskGetCurrentTaskHandle());

    vTaskSwitchContext();

    host_ctx_t *to = CTX_OF(xTaskGetCurrentTaskHandle());
    if (to != from)
        swapcontext(&from->uc, &to->uc);
}

portBASE_TYPE xPortStartScheduler(void)
{
    swapcontext(&scheduler_caller, &CTX_OF(xTaskGetCurrentTaskHandle())->uc);
    return pdTRUE;
}

void vPortEndScheduler(void)
{
    setcontext(&scheduler_caller);
}
