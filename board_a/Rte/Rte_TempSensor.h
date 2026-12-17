#ifndef RTE_TEMPSENSOR_H
#define RTE_TEMPSENSOR_H

/* RTE API of the TempSensor SWC: the only project header (with its Cfg) the SWC includes */

#include "Rte_Type.h"

/* ---- Ports ---- */
/* Client/Server: ambient temperature from IoHwAb [0.1 degC] */
Std_ReturnType Rte_Call_RpAmbientTempIo_Get(int16_t *TempDeciDegC);
/* Sender/Receiver: checked temperature for ThermalCtrl */
Std_ReturnType Rte_Write_PpAmbientTemp_Value(const AmbientTempType *Data);

/* ---- Runnable, called from Task_100ms ---- */
void TempSensor_Run100ms(void);

#endif /* RTE_TEMPSENSOR_H */
