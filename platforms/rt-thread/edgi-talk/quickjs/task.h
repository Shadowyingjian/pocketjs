#ifndef POCKET_QJS_TASK_COMPAT_H
#define POCKET_QJS_TASK_COMPAT_H

#include <rtthread.h>
#include "FreeRTOS.h"

static inline void vTaskSetTimeOutState(TimeOut_t *state)
{
    state->xOverflowCount = 0;
    state->xTimeOnEntering = (TickType_t)rt_tick_get();
}

#endif
