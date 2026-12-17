#ifndef RTE_THERMALCTRL_H
#define RTE_THERMALCTRL_H

/* RTE API of the ThermalCtrl SWC: the only project header (with its Cfg) the SWC includes */

#include "Rte_Type.h"

/* ---- Ports ---- */
/* Sender/Receiver: checked temperature from TempSensor */
Std_ReturnType Rte_Read_RpAmbientTemp_Value(AmbientTempType *Data);
/* Sender/Receiver: fan request and states, sent on CAN later */
Std_ReturnType Rte_Write_PpThermalStatus_Value(const ThermalStatusType *Data);

/* ---- Runnable, called from Task_100ms after TempSensor_Run100ms ---- */
void ThermalCtrl_Run100ms(void);

#endif /* RTE_THERMALCTRL_H */
