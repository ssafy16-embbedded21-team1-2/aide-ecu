#include <stddef.h>
#include "Os.h"
#include "stm32f1xx.h"

#define OS_US_PER_SECOND   (1000000UL)

static volatile TickType Os_CounterValue[OS_NUM_COUNTERS];

StatusType IncrementCounter(CounterType CounterID)
{
    StatusType status = E_OK;

    if (CounterID >= OS_NUM_COUNTERS) {
        status = E_OS_ID;
    } else if (Os_CounterValue[CounterID] >= OS_SYSTICK_MAX_ALLOWED_VALUE) {
        Os_CounterValue[CounterID] = 0U;
    } else {
        Os_CounterValue[CounterID]++;
    }

    return status;
}

StatusType GetCounterValue(CounterType CounterID, TickRefType Value)
{
    StatusType status = E_OK;

    if (CounterID >= OS_NUM_COUNTERS) {
        status = E_OS_ID;
    } else if (Value == NULL) {
        status = E_OS_VALUE;
    } else {
        *Value = Os_CounterValue[CounterID];
    }

    return status;
}

void StartOS(AppModeType Mode)
{
    (void)Mode;

    if (SysTick_Config(SystemCoreClock / (OS_US_PER_SECOND / OS_SYSTICK_PERIOD_US)) != 0U) {
        for (;;) {
        }
    }

    for (;;) {
    }
}
