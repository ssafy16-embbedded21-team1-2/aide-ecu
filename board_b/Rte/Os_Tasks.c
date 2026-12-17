#include "Os.h"
#include "Can.h"
#include "Com.h"
#include "FanCtrl.h"
#include "Dcm.h"
#include "BoardB_Dbg.h"

/* Priority = Os_Cfg index: Task_10ms runs first when both are due on the same tick */

TASK(Task_10ms)
{
    Can_MainFunction_Read();      /* receive: Can -> CanIf -> PduR -> Com */
    FanCtrl_MainFunction();       /* decide: command check, FAILSAFE, PWM */
    Com_MainFunctionTx();         /* every 10th call (100 ms): B_FAN_STATUS -> Can_Write */
    Dcm_MainFunction();           /* diag request (0x681) -> reply (0x640) */
    Can_MainFunction_Write();     /* tx confirmation */
    Can_MainFunction_BusOff();

    BoardB_Dbg_MainFunction10ms();
    (void)TerminateTask();
}

TASK(Task_100ms)
{
    BoardB_Dbg_MainFunction100ms();
    (void)TerminateTask();
}
