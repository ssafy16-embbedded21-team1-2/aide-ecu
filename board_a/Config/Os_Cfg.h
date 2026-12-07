#ifndef OS_CFG_H
#define OS_CFG_H

#define OsCounter_SysTick             ((CounterType)0U)
#define OS_NUM_COUNTERS               (1U)

#define OS_SYSTICK_PERIOD_US          (1000U)          /* 1 tick = 1 ms */
#define OS_SYSTICK_MAX_ALLOWED_VALUE  (0xFFFFFFFFUL)   /* OsCounterMaxAllowedValue, modulus = 2^32 */

#endif
