#include <stddef.h>
#include "Os_Internal.h"
#include "stm32f1xx.h"

#define OS_US_PER_SECOND   (1000000UL)
#define OS_INVALID_TASK    ((TaskType)0xFFU)

static volatile TickType Os_CounterValue[OS_NUM_COUNTERS];

typedef enum
{
	OS_TASK_SUSPENDED = 0,
	OS_TASK_READY,
	OS_TASK_RUNNING
} Os_TaskStateType;

static Os_TaskStateType	Os_TaskState[OS_NUM_TASKS];
static TaskType			Os_RunningTask = OS_INVALID_TASK;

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

StatusType ActivateTask(TaskType TaskID)
{
    StatusType status;

    if (TaskID >= OS_NUM_TASKS)
    {
        status = E_OS_ID;                       /* (1) invalid ID */
    }
    else if (Os_TaskState[TaskID] != OS_TASK_SUSPENDED)
    {
        status = E_OS_LIMIT;                    /* (2) BCC1: already active, this activation is lost */
    }
    else
    {
        Os_TaskState[TaskID] = OS_TASK_READY;   /* (3) SUSPENDED -> READY */
        status = E_OK;
    }
    return status;
}

StatusType TerminateTask(void)
{
    StatusType status;

    if (Os_RunningTask == OS_INVALID_TASK)
    {
        status = E_OS_CALLEVEL;                 /* (4) not called from a task */
    }
    else
    {
        Os_TaskState[Os_RunningTask] = OS_TASK_SUSPENDED;   /* (5) RUNNING -> SUSPENDED */
        Os_RunningTask = OS_INVALID_TASK;
        status = E_OK;                          /* deviation: returns to caller (D-030) */
    }
    return status;
}
