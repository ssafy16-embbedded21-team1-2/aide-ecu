#ifndef OS_H
#define OS_H

#include "Std_Types.h"   /* StatusType, E_OK (shared with Std_ReturnType) */

/* OS error codes (OSEK 13.1) */
#define E_OS_ID           ((StatusType)3U)
#define E_OS_VALUE        ((StatusType)8U)

/* OS types (OSEK 13.6.1, 13.7.1, SWS 8.3.15) */
typedef uint8_t    CounterType;
typedef uint32_t   TickType;
typedef TickType*  TickRefType;
typedef uint8_t    AppModeType;

#define OSDEFAULTAPPMODE  ((AppModeType)0U)

#include "Os_Cfg.h"

void       StartOS(AppModeType Mode);
StatusType IncrementCounter(CounterType CounterID);
StatusType GetCounterValue(CounterType CounterID, TickRefType Value);

#endif /* OS_H */
