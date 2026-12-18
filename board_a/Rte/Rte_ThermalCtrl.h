#ifndef RTE_THERMALCTRL_H
#define RTE_THERMALCTRL_H

/* RTE API of the ThermalCtrl SWC: the only project header (with its Cfg) the SWC includes */

#include <stdbool.h>
#include "Rte_Type.h"

/* ---- Ports ---- */
/* Sender/Receiver: checked temperature from TempSensor */
Std_ReturnType Rte_Read_RpAmbientTemp_Value(AmbientTempType *Data);
/* Sender/Receiver: fan request and states, sent on CAN later */
Std_ReturnType Rte_Write_PpThermalStatus_Value(const ThermalStatusType *Data);
/* Sender/Receiver: true while a fault injection runs (F-10). In AUTOSAR this would be a
   mode switch port from BswM/Dcm; here a plain S/R read is enough. */
Std_ReturnType Rte_Read_RpTestMode_Value(bool *TestActive);

/* ---- Runnable, called from Task_100ms after TempSensor_Run100ms ---- */
void ThermalCtrl_Run100ms(void);

#endif /* RTE_THERMALCTRL_H */
