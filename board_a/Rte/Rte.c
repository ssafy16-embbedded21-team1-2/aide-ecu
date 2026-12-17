#include <stddef.h>
#include "Rte_TempSensor.h"
#include "IoHwAb.h"

/* Hand-written RTE (in AUTOSAR this file is generated). Both sides of each port run in
   Task_100ms and the OS is non-preemptive, so the buffer needs no protection.
   Add it if a reader moves to an ISR or a preemptive task. */
static AmbientTempType Rte_AmbientTemp = { AMBIENT_TEMP_INVALID_VALUE, AMBIENT_TEMP_INIT };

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
