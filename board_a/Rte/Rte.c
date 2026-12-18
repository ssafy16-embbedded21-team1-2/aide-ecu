#include <stddef.h>
#include "Rte_TempSensor.h"
#include "Rte_ThermalCtrl.h"
#include "IoHwAb.h"
#include "Com.h"
#include "Cdd_FaultInj.h"
#include "Rte_DbgShell.h"

/* Hand-written RTE (in AUTOSAR this file is generated). Both sides of each port run in
   Task_100ms and the OS is non-preemptive, so the buffer needs no protection.
   Add it if a reader moves to an ISR or a preemptive task. */
static AmbientTempType Rte_AmbientTemp = { AMBIENT_TEMP_INVALID_VALUE, AMBIENT_TEMP_INIT };
/* Before the first ThermalCtrl run a reader already gets full cooling, never 0 % */
static ThermalStatusType Rte_ThermalStatus = { 100U, A_STATE_INIT, THERMAL_STATE_UNKNOWN, 0U };

Std_ReturnType Rte_Call_RpAmbientTempIo_Get(int16_t *TempDeciDegC)
{
    return IoHwAb_AmbientTemp_Get(TempDeciDegC);
}

Std_ReturnType Rte_Write_PpAmbientTemp_Value(const AmbientTempType *Data)
{
    Std_ReturnType status = E_NOT_OK;

    if (Data != NULL) {
        Rte_AmbientTemp = *Data;
        status = E_OK;
    }
    return status;
}

Std_ReturnType Rte_Read_RpAmbientTemp_Value(AmbientTempType *Data)
{
    Std_ReturnType status = E_NOT_OK;

    if (Data != NULL) {
        *Data  = Rte_AmbientTemp;
        status = E_OK;
    }
    return status;
}

Std_ReturnType Rte_Read_RpTestMode_Value(bool *TestActive)
{
    Std_ReturnType status = E_NOT_OK;

    if (TestActive != NULL) {
        *TestActive = Cdd_FaultInj_IsActive();
        status = E_OK;
    }
    return status;
}

/* Debug shell read access to the SWC outputs (like a Dcm DID read through the RTE) */
Std_ReturnType Rte_DbgShell_ReadStatus(AmbientTempType *Temp, ThermalStatusType *Thermal)
{
    Std_ReturnType status = E_NOT_OK;

    if ((Temp != NULL) && (Thermal != NULL)) {
        *Temp    = Rte_AmbientTemp;
        *Thermal = Rte_ThermalStatus;
        status   = E_OK;
    }
    return status;
}

/* a_state in bit 0~3, thermal_state in bit 4~7 (A_THERMAL_STATUS byte 5). Com handles whole bytes only. */
#define RTE_THERMAL_STATE_SHIFT     (4U)

/*
 * Signal mapping of PpThermalStatus to Com (in AUTOSAR the generated Rte_Write does this).
 * Both messages are filled here in one go, so they always carry the same period. The temperature
 * is the one ThermalCtrl just used: TempSensor runs before it in Task_100ms.
 * fault_flags carries the ThermalCtrl bits only for now (TEMP_SENSOR); the fan and bus-off bits
 * will be ORed in here from their own ports.
 */
static void Rte_SendThermalStatus(const ThermalStatusType *Data)
{
    const uint16_t temp   = (uint16_t)Rte_AmbientTemp.ValueDeciDegC;    /* two's complement, 0x7FFF = invalid */
    const uint8_t  states = (uint8_t)(Data->AState | (Data->ThermalState << RTE_THERMAL_STATE_SHIFT));

    (void)Com_SendSignal(ComConf_ComSignal_CmdDutyTarget, &Data->DutyTargetPct);

    (void)Com_SendSignal(ComConf_ComSignal_TempAmbient, &temp);
    (void)Com_SendSignal(ComConf_ComSignal_StatusDutyTarget, &Data->DutyTargetPct);
    (void)Com_SendSignal(ComConf_ComSignal_States, &states);
    (void)Com_SendSignal(ComConf_ComSignal_FaultFlags, &Data->FaultFlags);
}

Std_ReturnType Rte_Write_PpThermalStatus_Value(const ThermalStatusType *Data)
{
    Std_ReturnType status = E_NOT_OK;

    if (Data != NULL) {
        Rte_ThermalStatus = *Data;
        Rte_SendThermalStatus(Data);
        status = E_OK;
    }
    return status;
}
