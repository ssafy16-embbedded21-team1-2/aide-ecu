#include <stddef.h>
#include "Cdd_FaultInj.h"
#include "Cdd_FaultInj_Cfg.h"
#include "Os.h"         /* GetCounterValue: timeout by Os tick difference, not by call count */

/* ---- Debug entry (until the UART command exists, and kept for bench work) ----
 * In STM32CubeIDE Live Expressions: write Fault and TempDeciDegC first, then Cmd.
 * Cdd_FaultInj_MainFunction executes Cmd once and clears it back to 0.
 */
#define CDD_FAULTINJ_DBG_CMD_NONE       (0U)
#define CDD_FAULTINJ_DBG_CMD_START      (1U)
#define CDD_FAULTINJ_DBG_CMD_STOP       (2U)

typedef struct
{
    uint8_t Cmd;                        /* CDD_FAULTINJ_DBG_CMD_* */
    uint8_t Fault;                      /* Cdd_FaultInj_FaultType */
    int16_t TempDeciDegC;               /* [0.1 degC], TEMP_FIXED only */
} Cdd_FaultInj_DbgReqType;

/* Counters for the debugger; not used by the logic */
typedef struct
{
    uint16_t StartCount;
    uint16_t StopCount;
    uint16_t TimeoutCount;              /* injections ended by CDD_FAULTINJ_TIMEOUT_MS */
    uint16_t RejectCount;               /* Start refused (unknown fault, or compiled out) */
} Cdd_FaultInj_DbgType;

/* volatile: written by the debugger while the program runs */
volatile Cdd_FaultInj_DbgReqType Cdd_FaultInj_DbgReq = { CDD_FAULTINJ_DBG_CMD_NONE, 0U, 0 };
volatile Cdd_FaultInj_DbgType    Cdd_FaultInj_Dbg    = { 0U, 0U, 0U, 0U };

/* ---- State ---- */
static Cdd_FaultInj_FaultType Cdd_FaultInj_Fault        = CDD_FAULTINJ_NONE;
static int16_t                Cdd_FaultInj_TempDeciDegC = 0;
static TickType               Cdd_FaultInj_StartTick    = 0U;

#if (CDD_FAULTINJ_ENABLED == STD_ON)
static TickType Cdd_FaultInj_Now(void)
{
    TickType now = 0U;

    (void)GetCounterValue(OsCounter_SysTick, &now);
    return now;
}

static void Cdd_FaultInj_HandleDbgReq(void)
{
    const uint8_t cmd = Cdd_FaultInj_DbgReq.Cmd;

    if (cmd == CDD_FAULTINJ_DBG_CMD_START) {
        (void)Cdd_FaultInj_Start(Cdd_FaultInj_DbgReq.Fault, Cdd_FaultInj_DbgReq.TempDeciDegC);
    } else if (cmd == CDD_FAULTINJ_DBG_CMD_STOP) {
        Cdd_FaultInj_Stop();
    } else {
        /* NONE or an unknown command: nothing to do */
    }
    Cdd_FaultInj_DbgReq.Cmd = CDD_FAULTINJ_DBG_CMD_NONE;
}
#endif /* CDD_FAULTINJ_ENABLED */

void Cdd_FaultInj_Init(void)
{
    Cdd_FaultInj_Fault        = CDD_FAULTINJ_NONE;
    Cdd_FaultInj_TempDeciDegC = 0;
    Cdd_FaultInj_StartTick    = 0U;
}

Std_ReturnType Cdd_FaultInj_Start(Cdd_FaultInj_FaultType Fault, int16_t TempDeciDegC)
{
    Std_ReturnType status = E_NOT_OK;

#if (CDD_FAULTINJ_ENABLED == STD_ON)
    if ((Fault != CDD_FAULTINJ_NONE) && (Fault < CDD_FAULTINJ_NUM_FAULTS)) {
        Cdd_FaultInj_Fault        = Fault;
        Cdd_FaultInj_TempDeciDegC = TempDeciDegC;
        Cdd_FaultInj_StartTick    = Cdd_FaultInj_Now();
        Cdd_FaultInj_Dbg.StartCount++;
        status = E_OK;
    }
#else
    (void)Fault;
    (void)TempDeciDegC;
#endif
    if (status != E_OK) {
        Cdd_FaultInj_Dbg.RejectCount++;
    }
    return status;
}

void Cdd_FaultInj_Stop(void)
{
    if (Cdd_FaultInj_Fault != CDD_FAULTINJ_NONE) {
        Cdd_FaultInj_Dbg.StopCount++;
    }
    Cdd_FaultInj_Fault = CDD_FAULTINJ_NONE;
}

void Cdd_FaultInj_MainFunction(void)
{
#if (CDD_FAULTINJ_ENABLED == STD_ON)
    Cdd_FaultInj_HandleDbgReq();

    /* Unsigned difference: correct across the 32-bit wrap of the Os counter */
    if ((Cdd_FaultInj_Fault != CDD_FAULTINJ_NONE) &&
        ((TickType)(Cdd_FaultInj_Now() - Cdd_FaultInj_StartTick) >= CDD_FAULTINJ_TIMEOUT_MS)) {
        Cdd_FaultInj_Fault = CDD_FAULTINJ_NONE;
        Cdd_FaultInj_Dbg.TimeoutCount++;
    }
#endif
}

bool Cdd_FaultInj_IsActive(void)
{
    return (Cdd_FaultInj_Fault != CDD_FAULTINJ_NONE);
}

void Cdd_FaultInj_GetStatus(Cdd_FaultInj_StatusType *Status)
{
    if (Status == NULL) {
        return;
    }
    Status->Fault        = Cdd_FaultInj_Fault;
    Status->TempDeciDegC = Cdd_FaultInj_TempDeciDegC;
    Status->RemainingMs  = 0U;
    Status->TimeoutCount = Cdd_FaultInj_Dbg.TimeoutCount;
#if (CDD_FAULTINJ_ENABLED == STD_ON)
    if (Cdd_FaultInj_Fault != CDD_FAULTINJ_NONE) {
        const TickType elapsed = (TickType)(Cdd_FaultInj_Now() - Cdd_FaultInj_StartTick);

        Status->RemainingMs = (elapsed < CDD_FAULTINJ_TIMEOUT_MS) ? (CDD_FAULTINJ_TIMEOUT_MS - elapsed) : 0U;
    }
#endif
}

Cdd_FaultInj_FaultType Cdd_FaultInj_GetTempFault(int16_t *TempDeciDegC)
{
    const Cdd_FaultInj_FaultType fault = Cdd_FaultInj_Fault;

    if ((fault == CDD_FAULTINJ_TEMP_FIXED) && (TempDeciDegC != NULL)) {
        *TempDeciDegC = Cdd_FaultInj_TempDeciDegC;
    }
    return fault;
}
