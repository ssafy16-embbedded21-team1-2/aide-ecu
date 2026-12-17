#ifndef OS_CFG_H
#define OS_CFG_H

/* ---- Counters ---- */
#define OsCounter_SysTick             ((CounterType)0U)
#define OS_NUM_COUNTERS               (1U)

#define OS_SYSTICK_PERIOD_US          (1000U)          /* 1 tick = 1 ms */
#define OS_SYSTICK_MAX_ALLOWED_VALUE  (0xFFFFFFFFUL)   /* OsCounterMaxAllowedValue, modulus = 2^32 */

/* ---- Tasks: ID = table index = priority (smaller runs first), contiguous from 0 ---- */
#define OsTask_10ms                   ((TaskType)0U)
#define OsTask_100ms                  ((TaskType)1U)
#define OS_NUM_TASKS                  (2U)

#endif
