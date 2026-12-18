#include <stddef.h>
#include <stdbool.h>
#include "IoHwAb.h"
#include "Cdd_Bmp280.h"
#include "Cdd_FaultInj.h"

#define IOHWAB_CENTI_PER_DECI       (10)
#define IOHWAB_ROUND_HALF           (IOHWAB_CENTI_PER_DECI / 2)

/* 0.01 degC -> 0.1 degC, rounded to nearest. C division truncates toward zero,
   so a negative value needs the half subtracted, not added. */
static int32_t IoHwAb_CentiToDeci(int32_t Centi)
{
    const int32_t half = (Centi >= 0) ? IOHWAB_ROUND_HALF : -IOHWAB_ROUND_HALF;

    return (Centi + half) / IOHWAB_CENTI_PER_DECI;
}

/* Last real value, only for TEMP_STUCK: not updated while the injection runs, so the signal
   freezes at the value read just before the start. Cleared by a failed read, so a sensor that
   is already failing is not hidden behind an old value (STUCK then acts as no response). */
static int16_t IoHwAb_LastAmbientDeci  = 0;
static bool    IoHwAb_LastAmbientValid = false;

/* Real value from the BMP280 CDD */
static Std_ReturnType IoHwAb_AmbientTemp_GetReal(int16_t *TempDeciDegC)
{
    Std_ReturnType status = E_NOT_OK;
    int32_t        centi  = 0;
    int32_t        deci;

    IoHwAb_LastAmbientValid = false;
    if (Cdd_Bmp280_GetTemperature(&centi) == E_OK) {
        deci = IoHwAb_CentiToDeci(centi);
        /* A corrupted raw value must not wrap into a plausible int16 */
        if ((deci >= INT16_MIN) && (deci <= INT16_MAX)) {
            *TempDeciDegC = (int16_t)deci;
            IoHwAb_LastAmbientDeci  = (int16_t)deci;
            IoHwAb_LastAmbientValid = true;
            status = E_OK;
        }
    }
    return status;
}

/*
 * Fault injection (F-10) replaces the signal here, at the lowest point the SWCs see, so the
 * TempSensor debounce and the ThermalCtrl failsafe run exactly as for a real sensor fault.
 * This is not a fault strategy (IoHwAb039): nothing is judged here, the value is only swapped.
 */
Std_ReturnType IoHwAb_AmbientTemp_Get(int16_t *TempDeciDegC)
{
    Std_ReturnType         status = E_NOT_OK;
    int16_t                fake   = 0;
    Cdd_FaultInj_FaultType fault;

    if (TempDeciDegC != NULL) {
        fault = Cdd_FaultInj_GetTempFault(&fake);
        if (fault == CDD_FAULTINJ_TEMP_NO_RESPONSE) {
            status = E_NOT_OK;                          /* same as a failed I2C read */
        } else if (fault == CDD_FAULTINJ_TEMP_FIXED) {
            *TempDeciDegC = fake;
            status = E_OK;
        } else if (fault == CDD_FAULTINJ_TEMP_STUCK) {
            /* No real value since boot: nothing to freeze, behaves like no response */
            if (IoHwAb_LastAmbientValid) {
                *TempDeciDegC = IoHwAb_LastAmbientDeci;
                status = E_OK;
            }
        } else {
            status = IoHwAb_AmbientTemp_GetReal(TempDeciDegC);
        }
    }
    return status;
}
