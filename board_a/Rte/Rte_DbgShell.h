#ifndef RTE_DBGSHELL_H
#define RTE_DBGSHELL_H

/*
 * RTE access for the debug shell CDD: reads the last values written by TempSensor and
 * ThermalCtrl. In AUTOSAR a BSW reads SWC data through the RTE too (e.g. Dcm DIDs);
 * here it is one hand-written function instead of generated ports.
 */

#include "Rte_Type.h"

Std_ReturnType Rte_DbgShell_ReadStatus(AmbientTempType *Temp, ThermalStatusType *Thermal);

#endif /* RTE_DBGSHELL_H */
