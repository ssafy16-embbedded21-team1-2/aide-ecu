#ifndef RTE_CANMONITOR_H
#define RTE_CANMONITOR_H

/* RTE API of the CanMonitor SWC: the only project header (with its Cfg) the SWC includes */

#include "Rte_Type.h"

/* ---- Ports ---- */
/* Sender/Receiver from the CAN stack: bus-off count and sent A_THERMAL_STATUS frames.
   Always E_OK with valid data (last-is-best read, no "new data" flag). */
Std_ReturnType Rte_Read_RpCanStatus_Value(CanStatusType *Data);
/* Sender/Receiver: monitor result, its fault bit goes into A_THERMAL_STATUS fault_flags */
Std_ReturnType Rte_Write_PpCanMonitor_Value(const CanMonitorStatusType *Data);

/* ---- Runnable, called from Task_10ms right after Can_MainFunction_BusOff ---- */
void CanMonitor_Run10ms(void);

#endif /* RTE_CANMONITOR_H */
