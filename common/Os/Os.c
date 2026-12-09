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

#define OS_OVERRUN_COUNT_MAX	(0xFFFFU)

static TickType	Os_TaskNextDue[OS_NUM_TASKS];
static uint16_t	Os_TaskOverrunCount[OS_NUM_TASKS];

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

static void Os_AddOverrun(TaskType TaskID, uint32_t count)
{
    uint32_t sum = (uint32_t)Os_TaskOverrunCount[TaskID] + count;

    Os_TaskOverrunCount[TaskID] =
        (sum > OS_OVERRUN_COUNT_MAX) ? (uint16_t)OS_OVERRUN_COUNT_MAX : (uint16_t)sum;
}

/* Step 1: activate every task whose time has come (fixed timetable, D-030) */
static void Os_ActivateDueTasks(TickType now)
{
    TaskType id;

    for (id = 0U; id < OS_NUM_TASKS; id++) {
        TickType period = Os_TaskCfg[id].PeriodTicks;

        if ((int32_t)(now - Os_TaskNextDue[id]) >= 0) {
            if (ActivateTask(id) != E_OK) {
                Os_AddOverrun(id, 1U);              /* previous run not finished */
            }
            Os_TaskNextDue[id] += period;

            if ((int32_t)(now - Os_TaskNextDue[id]) >= 0) {
                /* still behind: skip missed periods, count them */
                uint32_t skipped = ((now - Os_TaskNextDue[id]) / period) + 1U;

                Os_TaskNextDue[id] += skipped * period;
                Os_AddOverrun(id, skipped);
            }
        }
    }
}

/* Step 2: run only the highest-priority READY task (index order), then return */
static void Os_DispatchOne(void)
{
    TaskType id;

    for (id = 0U; id < OS_NUM_TASKS; id++) {
        if (Os_TaskState[id] == OS_TASK_READY) {
            Os_TaskState[id] = OS_TASK_RUNNING;
            Os_RunningTask   = id;

            Os_TaskCfg[id].Entry();

            /* clean up even if the body returned without TerminateTask (D-030) */
            Os_TaskState[id] = OS_TASK_SUSPENDED;
            Os_RunningTask   = OS_INVALID_TASK;
            break;
        }
    }
}

void StartOS(AppModeType Mode)
{
    TickType now;
    TaskType id;

    (void)Mode;

    if (SysTick_Config(SystemCoreClock / (OS_US_PER_SECOND / OS_SYSTICK_PERIOD_US)) != 0U) {
        for (;;) {
        }
    }

    (void)GetCounterValue(OsCounter_SysTick, &now);
    for (id = 0U; id < OS_NUM_TASKS; id++) {
        Os_TaskNextDue[id] = now + Os_TaskCfg[id].OffsetTicks;
    }

    for (;;) {                                      /* dispatcher loop */
        (void)GetCounterValue(OsCounter_SysTick, &now);
        Os_ActivateDueTasks(now);
        Os_DispatchOne();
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
