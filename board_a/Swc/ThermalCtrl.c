/*
 * Control SWC: ambient temperature -> fan duty request and thermal state.
 * Uses RTE calls only: no HAL, no IoHwAb, no CAN.
 *
 *   temperature INIT   -> a_state INIT,     duty 100 %, thermal state UNKNOWN
 *   temperature VALID  -> a_state NORMAL,   duty from the fan curve
 *   temperature FAULT  -> a_state FAILSAFE, duty 100 %, thermal state UNKNOWN
 *   fault injection on -> a_state TEST, duty and thermal state as decided above
 *
 * fault_flags: TEMP_SENSOR while the temperature is FAULT (not in INIT: no fault confirmed yet).
 * Without a trusted temperature the safe state is maximum cooling, not a stopped fan.
 * The debounce of the sensor fault is done in TempSensor, so there is none here.
 */
#include <stdbool.h>
#include "Rte_ThermalCtrl.h"
#include "ThermalCtrl_Cfg.h"

typedef struct
{
    int16_t TempDeciDegC;
    uint8_t DutyPct;
} ThermalCtrl_CurvePointType;

static const ThermalCtrl_CurvePointType ThermalCtrl_Curve[] = { THERMALCTRL_CURVE_POINTS };

#define THERMALCTRL_CURVE_COUNT     (sizeof(ThermalCtrl_Curve) / sizeof(ThermalCtrl_Curve[0]))

_Static_assert(THERMALCTRL_OVERHEAT_DECI_DEGC > THERMALCTRL_WARN_DECI_DEGC,
               "overheat threshold must be above the warning threshold");

/* Hysteresis memory: which thresholds are currently exceeded */
static bool ThermalCtrl_FanOn    = false;
static bool ThermalCtrl_Warn     = false;
static bool ThermalCtrl_Overheat = false;

/* On at Threshold, off below (Threshold - hysteresis) */
static bool ThermalCtrl_IsAbove(bool WasAbove, int16_t TempDeciDegC, int16_t Threshold)
{
    int32_t limit = Threshold;

    if (WasAbove) {
        limit -= THERMALCTRL_HYST_DECI_DEGC;
    }
    return (TempDeciDegC >= limit);
}

/* Curve value for a running fan; below the first point (hysteresis band) it stays at the first duty */
static uint8_t ThermalCtrl_CurveDuty(int16_t TempDeciDegC)
{
    uint8_t duty = ThermalCtrl_Curve[0].DutyPct;

    for (uint32_t i = 1U; i < THERMALCTRL_CURVE_COUNT; i++) {
        const ThermalCtrl_CurvePointType *lo = &ThermalCtrl_Curve[i - 1U];
        const ThermalCtrl_CurvePointType *hi = &ThermalCtrl_Curve[i];

        if (TempDeciDegC >= hi->TempDeciDegC) {
            duty = hi->DutyPct;                     /* at or past this segment */
        } else {
            if (TempDeciDegC > lo->TempDeciDegC) {
                int32_t span = (int32_t)hi->TempDeciDegC - lo->TempDeciDegC;
                int32_t rise = ((int32_t)hi->DutyPct - lo->DutyPct) *
                               ((int32_t)TempDeciDegC - lo->TempDeciDegC);

                duty = (uint8_t)(lo->DutyPct + ((rise + (span / 2)) / span));   /* rounded to 1 % */
            }
            break;
        }
    }
    return duty;
}

static void ThermalCtrl_Normal(int16_t TempDeciDegC, ThermalStatusType *Out)
{
    ThermalCtrl_FanOn    = ThermalCtrl_IsAbove(ThermalCtrl_FanOn, TempDeciDegC,
                                               ThermalCtrl_Curve[0].TempDeciDegC);
    ThermalCtrl_Warn     = ThermalCtrl_IsAbove(ThermalCtrl_Warn, TempDeciDegC,
                                               THERMALCTRL_WARN_DECI_DEGC);
    ThermalCtrl_Overheat = ThermalCtrl_IsAbove(ThermalCtrl_Overheat, TempDeciDegC,
                                               THERMALCTRL_OVERHEAT_DECI_DEGC);

    Out->AState        = A_STATE_NORMAL;
    Out->DutyTargetPct = ThermalCtrl_FanOn ? ThermalCtrl_CurveDuty(TempDeciDegC) : 0U;

    if (ThermalCtrl_Overheat) {
        Out->ThermalState = THERMAL_STATE_OVERHEAT;
    } else if (ThermalCtrl_Warn) {
        Out->ThermalState = THERMAL_STATE_WARNING;
    } else {
        Out->ThermalState = THERMAL_STATE_NORMAL;
    }
}

static void ThermalCtrl_FullCooling(AStateType AState, ThermalStatusType *Out)
{
    /* Forget the history: the first valid temperature is judged with the rising thresholds */
    ThermalCtrl_FanOn    = false;
    ThermalCtrl_Warn     = false;
    ThermalCtrl_Overheat = false;

    Out->DutyTargetPct = THERMALCTRL_DUTY_MAX_PCT;
    Out->AState        = AState;
    Out->ThermalState  = THERMAL_STATE_UNKNOWN;
}

void ThermalCtrl_Run100ms(void)
{
    AmbientTempType   temp       = { AMBIENT_TEMP_INVALID_VALUE, AMBIENT_TEMP_FAULT };
    bool              testActive = false;
    ThermalStatusType out;

    (void)Rte_Read_RpAmbientTemp_Value(&temp);      /* on failure temp stays FAULT -> failsafe */

    if (temp.Status == AMBIENT_TEMP_VALID) {
        ThermalCtrl_Normal(temp.ValueDeciDegC, &out);
    } else if (temp.Status == AMBIENT_TEMP_INIT) {
        ThermalCtrl_FullCooling(A_STATE_INIT, &out);
    } else {
        ThermalCtrl_FullCooling(A_STATE_FAILSAFE, &out);    /* FAULT or an undefined status */
    }
    /* Same condition as FAILSAFE above, so the bit and the state always agree */
    out.FaultFlags = (AFaultFlagsType)(((temp.Status == AMBIENT_TEMP_VALID) ||
                                        (temp.Status == AMBIENT_TEMP_INIT)) ? 0U : A_FAULT_TEMP_SENSOR);
    /* Label only: the fan request stays the real decision, so the failsafe still works
       while testing. On a read failure testActive stays false (no false TEST). */
    (void)Rte_Read_RpTestMode_Value(&testActive);
    if (testActive) {
        out.AState = A_STATE_TEST;
    }
    (void)Rte_Write_PpThermalStatus_Value(&out);
}
