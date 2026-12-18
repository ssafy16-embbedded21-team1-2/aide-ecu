#ifndef RTE_FANMONITOR_H
#define RTE_FANMONITOR_H

/* RTE API of the FanMonitor SWC: the only project header (with its Cfg) the SWC includes */

#include "Rte_Type.h"

/* Rte_Read result when no new frame arrived since the last read.
   Value of RTE_E_NO_DATA in the AUTOSAR RTE (to be checked against the RTE SWS). */
#define RTE_E_NO_DATA               ((Std_ReturnType)131U)

/* ---- Ports ---- */
/* Sender/Receiver from Com: B_FAN_STATUS. E_OK = a new frame since the last call (read once),
   RTE_E_NO_DATA = nothing new, Data unchanged. A standard last-is-best Rte_Read does not report
   "new"; this one does, like Com_GetRxUpdate (project simplification). */
Std_ReturnType Rte_Read_RpBFanStatus_Frame(BFanStatusFrameType *Data);
/* Sender/Receiver from ThermalCtrl: the duty board A commands now (A_FAN_CMD) [%] */
Std_ReturnType Rte_Read_RpFanCmd_DutyPct(uint8_t *DutyPct);
/* Client/Server: free-running time [ms] (Os counter, 1 tick = 1 ms) for timeouts */
Std_ReturnType Rte_Call_RpOsTime_GetMs(uint32_t *TimeMs);
/* Sender/Receiver: monitor result, its fault bits go into A_THERMAL_STATUS fault_flags */
Std_ReturnType Rte_Write_PpFanMonitor_Value(const FanMonitorStatusType *Data);

/* ---- Runnable, called from Task_10ms right after Can_MainFunction_Read ---- */
void FanMonitor_Run10ms(void);

#endif /* RTE_FANMONITOR_H */
