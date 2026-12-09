#ifndef OS_INTERNAL_H
#define OS_INTERNAL_H

#include "Os.h"

/* Converts a period in ms to Os ticks */
#define OS_MS_TO_TICKS(ms)   ((TickType)(((ms) * 1000UL) / OS_SYSTICK_PERIOD_US))

/* Static configuration of one periodic task (used by Os.c and Os_Cfg.c only) */
typedef struct
{
    void     (*Entry)(void);    /* task body, defined with TASK() */
    TickType PeriodTicks;       /* activation period [tick] */
    TickType OffsetTicks;       /* first activation after StartOS [tick] */
} Os_TaskCfgType;

extern const Os_TaskCfgType Os_TaskCfg[OS_NUM_TASKS];

#endif /* OS_INTERNAL_H */
