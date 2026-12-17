#include <stddef.h>
#include "IoHwAb.h"
#include "Cdd_Bmp280.h"

#define IOHWAB_CENTI_PER_DECI       (10)
#define IOHWAB_ROUND_HALF           (IOHWAB_CENTI_PER_DECI / 2)

/* 0.01 degC -> 0.1 degC, rounded to nearest. C division truncates toward zero,
   so a negative value needs the half subtracted, not added. */
static int32_t IoHwAb_CentiToDeci(int32_t Centi)
{
    const int32_t half = (Centi >= 0) ? IOHWAB_ROUND_HALF : -IOHWAB_ROUND_HALF;

    return (Centi + half) / IOHWAB_CENTI_PER_DECI;
}

Std_ReturnType IoHwAb_AmbientTemp_Get(int16_t *TempDeciDegC)
{
    Std_ReturnType status = E_NOT_OK;
    int32_t        centi  = 0;
    int32_t        deci;

    if ((TempDeciDegC != NULL) && (Cdd_Bmp280_GetTemperature(&centi) == E_OK)) {
        deci = IoHwAb_CentiToDeci(centi);
        /* A corrupted raw value must not wrap into a plausible int16 */
        if ((deci >= INT16_MIN) && (deci <= INT16_MAX)) {
            *TempDeciDegC = (int16_t)deci;
            status = E_OK;
        }
    }
    return status;
}
