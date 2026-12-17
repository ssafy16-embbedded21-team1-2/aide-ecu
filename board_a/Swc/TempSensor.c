/*
 * Sensor SWC: decides whether the ambient temperature can be trusted.
 * Uses RTE calls only: no HAL, no IoHwAb, no CDD.
 *
 *   INIT  --first good sample-->       VALID
 *   INIT, VALID --CONFIRM bad in a row--> FAULT
 *   FAULT --HEAL good in a row-->      VALID
 *
 * What to do without a temperature (fan 100 %) is decided by ThermalCtrl, not here.
 */
#include "Rte_TempSensor.h"
#include "TempSensor_Cfg.h"

static AmbientTempType TempSensor_Out = { AMBIENT_TEMP_INVALID_VALUE, AMBIENT_TEMP_INIT };
static uint8_t         TempSensor_BadCount  = 0U;   /* consecutive bad samples, stops at CONFIRM */
static uint8_t         TempSensor_GoodCount = 0U;   /* consecutive good samples while in FAULT */

static void TempSensor_OnGoodSample(int16_t TempDeciDegC)
{
    TempSensor_BadCount = 0U;

    if (TempSensor_Out.Status == AMBIENT_TEMP_FAULT) {
        TempSensor_GoodCount++;
        if (TempSensor_GoodCount < TEMPSENSOR_FAULT_HEAL_COUNT) {
            return;                                 /* still a fault, output stays invalid */
        }
    }
    TempSensor_Out.ValueDeciDegC = TempDeciDegC;
    TempSensor_Out.Status        = AMBIENT_TEMP_VALID;
}

static void TempSensor_OnBadSample(void)
{
    TempSensor_GoodCount = 0U;

    if (TempSensor_BadCount < TEMPSENSOR_FAULT_CONFIRM_COUNT) {
        TempSensor_BadCount++;                      /* not confirmed yet: last output is held */
    }
    if (TempSensor_BadCount >= TEMPSENSOR_FAULT_CONFIRM_COUNT) {
        TempSensor_Out.ValueDeciDegC = AMBIENT_TEMP_INVALID_VALUE;
        TempSensor_Out.Status        = AMBIENT_TEMP_FAULT;
    }
}

void TempSensor_Run100ms(void)
{
    int16_t temp = 0;

    if ((Rte_Call_RpAmbientTempIo_Get(&temp) == E_OK) &&
        (temp >= TEMPSENSOR_MIN_DECI_DEGC) && (temp <= TEMPSENSOR_MAX_DECI_DEGC)) {
        TempSensor_OnGoodSample(temp);
    } else {
        TempSensor_OnBadSample();
    }
    (void)Rte_Write_PpAmbientTemp_Value(&TempSensor_Out);
}
