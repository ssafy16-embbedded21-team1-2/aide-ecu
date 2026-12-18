#ifndef CDD_FAULTINJ_H
#define CDD_FAULTINJ_H

/*
 * CDD fault injection (function spec F-10, D-039): replaces a hardware signal with a fake
 * one so that everything above it (SWC debounce, failsafe, CAN) runs exactly as in a real
 * fault. AUTOSAR has no standard module for this, so it is a complex driver.
 *
 *   entry (UART command; later a diagnostic service) -> Cdd_FaultInj_Start / _Stop
 *   IoHwAb_AmbientTemp_Get -> Cdd_FaultInj_GetTempFault  (where the fake value goes in)
 *   RTE (test mode port)   -> Cdd_FaultInj_IsActive      (ThermalCtrl reports a_state TEST)
 *
 * Every function runs in task context (Task_10ms or Task_100ms). The OS is non-preemptive,
 * so the two never interleave and no protection is needed. Do not call from an ISR.
 */

#include <stdbool.h>
#include "Std_Types.h"

typedef uint8_t Cdd_FaultInj_FaultType;
#define CDD_FAULTINJ_NONE               ((Cdd_FaultInj_FaultType)0U)
#define CDD_FAULTINJ_TEMP_NO_RESPONSE   ((Cdd_FaultInj_FaultType)1U)    /* sensor gives no value */
#define CDD_FAULTINJ_TEMP_FIXED         ((Cdd_FaultInj_FaultType)2U)    /* sensor gives a set value */
#define CDD_FAULTINJ_TEMP_STUCK         ((Cdd_FaultInj_FaultType)3U)    /* value frozen at the last real one */
#define CDD_FAULTINJ_NUM_FAULTS         (4U)

/*
 * Test cases of the function spec built from these types:
 *   1 no response     TEMP_NO_RESPONSE
 *   2 overheat        TEMP_FIXED, 310 (31.0 degC)
 *   3 out of range    TEMP_FIXED, 1500 (150.0 degC) -> caught by the TempSensor range check
 *   4 stuck value     TEMP_STUCK -> NOT detected by the ECU (no plausibility check on a constant value)
 */

/* Snapshot for the debug shell */
typedef struct
{
    Cdd_FaultInj_FaultType Fault;           /* NONE if no injection */
    int16_t                TempDeciDegC;    /* TEMP_FIXED value [0.1 degC] */
    uint32_t               RemainingMs;     /* until the automatic end, 0 if none */
    uint16_t               TimeoutCount;    /* injections ended by the timeout since boot */
} Cdd_FaultInj_StatusType;

void Cdd_FaultInj_Init(void);

/*
 * Starts (or replaces) an injection; the timeout starts again.
 * TempDeciDegC [0.1 degC] is used by TEMP_FIXED only (TEMP_STUCK takes its value in IoHwAb). A value outside the sensor range
 * (e.g. 1500 = 150.0 degC) is passed on as it is: it tests the range check of TempSensor.
 * E_NOT_OK: unknown fault, NONE, or injection compiled out.
 */
Std_ReturnType Cdd_FaultInj_Start(Cdd_FaultInj_FaultType Fault, int16_t TempDeciDegC);
void           Cdd_FaultInj_Stop(void);

/* Call once per Task_100ms, before the SWCs: ends an injection after its timeout */
void           Cdd_FaultInj_MainFunction(void);

bool           Cdd_FaultInj_IsActive(void);

void           Cdd_FaultInj_GetStatus(Cdd_FaultInj_StatusType *Status);

/* Temperature fault now active (NONE if none). *TempDeciDegC is written for TEMP_FIXED only. */
Cdd_FaultInj_FaultType Cdd_FaultInj_GetTempFault(int16_t *TempDeciDegC);

#endif /* CDD_FAULTINJ_H */
