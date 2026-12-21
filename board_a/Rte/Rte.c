#include <stddef.h>
#include "Rte_TempSensor.h"
#include "Rte_ThermalCtrl.h"
#include "Rte_FanMonitor.h"
#include "Rte_CanMonitor.h"
#include "IoHwAb.h"
#include "Os.h"
#include "Com.h"
#include "CanIf.h"
#include "Cdd_FaultInj.h"
#include "Rte_DbgShell.h"

/* Hand-written RTE (in AUTOSAR this file is generated). Both sides of each port run in
   Task_100ms and the OS is non-preemptive, so the buffer needs no protection.
   Add it if a reader moves to an ISR or a preemptive task. */
static AmbientTempType Rte_AmbientTemp = { AMBIENT_TEMP_INVALID_VALUE, AMBIENT_TEMP_INIT };
/* Before the first ThermalCtrl run a reader already gets full cooling, never 0 % */
static ThermalStatusType Rte_ThermalStatus = { 100U, A_STATE_INIT, THERMAL_STATE_UNKNOWN, 0U };
/* Written by FanMonitor (Task_10ms), read when Task_100ms sends A_THERMAL_STATUS.
   Non-preemptive OS: a task never interrupts another one, so no protection is needed. */
static FanMonitorStatusType Rte_FanMonitor = { { 0U, 0U, B_FAN_STATE_INIT, 0U, 0U }, false, 0U };
/* Written by CanMonitor (Task_10ms), read when Task_100ms sends A_THERMAL_STATUS. Same reasoning. */
static CanMonitorStatusType Rte_CanMonitor = { 0U };

/* Rte_Call_RpOsTime_GetMs hands out Os ticks as ms */
_Static_assert(OS_SYSTICK_PERIOD_US == 1000U, "Os tick must be 1 ms");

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

/* Signal mapping of B_FAN_STATUS from Com (in AUTOSAR the generated Rte_Read does this).
   Com_RxBuf is written by Can_MainFunction_Read earlier in the same Task_10ms, not by an ISR,
   so the five signals always come from the same frame. */
Std_ReturnType Rte_Read_RpBFanStatus_Frame(BFanStatusFrameType *Data)
{
    Std_ReturnType status = E_NOT_OK;

    if (Data != NULL) {
        if (Com_GetRxUpdate(PduConf_RxPdu_B_FAN_STATUS) == 0U) {
            status = RTE_E_NO_DATA;
        } else {
            (void)Com_ReceiveSignal(ComConf_ComSignal_FanRpm, &Data->FanRpm);
            (void)Com_ReceiveSignal(ComConf_ComSignal_FanDutyActual, &Data->DutyActualPct);
            (void)Com_ReceiveSignal(ComConf_ComSignal_FanState, &Data->FanState);
            (void)Com_ReceiveSignal(ComConf_ComSignal_FanFaultFlags, &Data->BFaultFlags);
            (void)Com_ReceiveSignal(ComConf_ComSignal_FanAlive, &Data->AliveCnt);
            status = E_OK;
        }
    }
    return status;
}

Std_ReturnType Rte_Call_RpOsTime_GetMs(uint32_t *TimeMs)
{
    Std_ReturnType status = E_NOT_OK;
    TickType       ticks  = 0U;

    if ((TimeMs != NULL) && (GetCounterValue(OsCounter_SysTick, &ticks) == E_OK)) {
        *TimeMs = (uint32_t)ticks;                  /* 1 tick = 1 ms (static assert above) */
        status  = E_OK;
    }
    return status;
}

Std_ReturnType Rte_Read_RpFanCmd_DutyPct(uint8_t *DutyPct)
{
    Std_ReturnType status = E_NOT_OK;

    if (DutyPct != NULL) {
        *DutyPct = Rte_ThermalStatus.DutyTargetPct;     /* same value as A_FAN_CMD byte 0 */
        status   = E_OK;
    }
    return status;
}

Std_ReturnType Rte_Write_PpFanMonitor_Value(const FanMonitorStatusType *Data)
{
    Std_ReturnType status = E_NOT_OK;

    if (Data != NULL) {
        Rte_FanMonitor = *Data;
        status = E_OK;
    }
    return status;
}

/* Signal mapping of the CAN status: the counters come from the CAN stack (in AUTOSAR the generated
   Rte_Read does this). Bus-off count: CanIf, written by Can_MainFunction_BusOff. Frames sent: Com,
   written by Can_MainFunction_Write. Both run in Task_10ms before CanMonitor, not in an ISR,
   so the two counters are from the same moment. */
Std_ReturnType Rte_Read_RpCanStatus_Value(CanStatusType *Data)
{
    Std_ReturnType status = E_NOT_OK;

    if (Data != NULL) {
        Data->BusOffCount       = CanIf_BusOffCount;
        Data->StatusTxConfCount = Com_TxConfCountPdu[PduConf_TxPdu_A_THERMAL_STATUS];
        status = E_OK;
    }
    return status;
}

Std_ReturnType Rte_Write_PpCanMonitor_Value(const CanMonitorStatusType *Data)
{
    Std_ReturnType status = E_NOT_OK;

    if (Data != NULL) {
        Rte_CanMonitor = *Data;
        status = E_OK;
    }
    return status;
}

/* fault_flags as sent in A_THERMAL_STATUS: ThermalCtrl bits + FanMonitor bits + CanMonitor bit */
static AFaultFlagsType Rte_CombinedFaultFlags(AFaultFlagsType ThermalFlags)
{
    return (AFaultFlagsType)(ThermalFlags |
                             (Rte_FanMonitor.FaultFlags & A_FAULT_FAN_MASK) |
                             (Rte_CanMonitor.FaultFlags & A_FAULT_CAN_MASK));
}

/* Debug shell read access to the SWC outputs (like a Dcm DID read through the RTE) */
Std_ReturnType Rte_DbgShell_ReadStatus(AmbientTempType *Temp, ThermalStatusType *Thermal)
{
    Std_ReturnType status = E_NOT_OK;

    if ((Temp != NULL) && (Thermal != NULL)) {
        *Temp    = Rte_AmbientTemp;
        *Thermal = Rte_ThermalStatus;
        Thermal->FaultFlags = Rte_CombinedFaultFlags(Rte_ThermalStatus.FaultFlags);  /* same as on CAN */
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
 * fault_flags = ThermalCtrl bits (TEMP_SENSOR) | FanMonitor bits (bits 2~4) | CanMonitor bit (bit 5).
 * FanMonitor and CanMonitor run in Task_10ms, so their values here are at most 10 ms old.
 */
static void Rte_SendThermalStatus(const ThermalStatusType *Data)
{
    const uint16_t temp   = (uint16_t)Rte_AmbientTemp.ValueDeciDegC;    /* two's complement, 0x7FFF = invalid */
    const uint8_t  states = (uint8_t)(Data->AState | (Data->ThermalState << RTE_THERMAL_STATE_SHIFT));
    const uint8_t  flags  = Rte_CombinedFaultFlags(Data->FaultFlags);

    (void)Com_SendSignal(ComConf_ComSignal_CmdDutyTarget, &Data->DutyTargetPct);

    (void)Com_SendSignal(ComConf_ComSignal_TempAmbient, &temp);
    (void)Com_SendSignal(ComConf_ComSignal_StatusDutyTarget, &Data->DutyTargetPct);
    (void)Com_SendSignal(ComConf_ComSignal_States, &states);
    (void)Com_SendSignal(ComConf_ComSignal_FaultFlags, &flags);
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
