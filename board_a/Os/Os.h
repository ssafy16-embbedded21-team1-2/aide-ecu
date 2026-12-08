#ifndef OS_H
#define OS_H

#include "Std_Types.h"

/* ---- Error codes (OSEK values) ---- */
#define E_OS_CALLEVEL       ((StatusType)2U)
#define E_OS_ID             ((StatusType)3U)
#define E_OS_LIMIT          ((StatusType)4U)
#define E_OS_VALUE          ((StatusType)8U)

/* ---- Types ---- */
typedef uint8_t     CounterType;
typedef uint32_t    TickType;
typedef TickType*   TickRefType;
typedef uint8_t     AppModeType;
typedef uint8_t     TaskType;

#define OSDEFAULTAPPMODE    ((AppModeType)0U)

/* ---- Task body definition / declaration (OSEK names, prefixed to avoid clashes) ---- */
#define TASK(TaskName)          void Os_Task_##TaskName(void)
#define DeclareTask(TaskName)   extern void Os_Task_##TaskName(void)

/* ---- Configuration (uses the types above, so include after them) ---- */
#include "Os_Cfg.h"

/* ---- API ---- */
void       StartOS(AppModeType Mode);
StatusType IncrementCounter(CounterType CounterID);
StatusType GetCounterValue(CounterType CounterID, TickRefType Value);
StatusType ActivateTask(TaskType TaskID);
StatusType TerminateTask(void);

#endif /* OS_H */
