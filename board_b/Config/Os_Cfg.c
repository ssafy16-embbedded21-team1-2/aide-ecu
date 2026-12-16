#include "Os_Internal.h"

DeclareTask(Task_10ms);
DeclareTask(Task_100ms);

/* Index = priority: smaller index runs first when several tasks are READY */
const Os_TaskCfgType Os_TaskCfg[OS_NUM_TASKS] =
{
    [OsTask_10ms]  = { Os_Task_Task_10ms,  OS_MS_TO_TICKS(10U),  0U },
    [OsTask_100ms] = { Os_Task_Task_100ms, OS_MS_TO_TICKS(100U), 0U },
};
