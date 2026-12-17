#ifndef CDD_BMP280_H
#define CDD_BMP280_H

/*
 * Complex Device Driver: BMP280 ambient temperature over I2C1.
 * AUTOSAR Classic has no I2C driver in the MCAL, so the bus access and the
 * device protocol live here (HAL is used only inside this module).
 * Callers above (IoHwAb) use Cdd_Bmp280_GetTemperature only.
 */

#include "Std_Types.h"

/* Init: I2C bus clear (bit-banged, about 0.1 ms) + I2C1 peripheral. No sensor access:
   sensor setup runs in the first MainFunction call. */
void           Cdd_Bmp280_Init(void);

/* Periodic job (BSW main function), task context only: sensor setup or one temperature read */
void           Cdd_Bmp280_MainFunction(void);

/* Latest temperature [0.01 degC]. E_OK only if the last periodic read gave a valid value. */
Std_ReturnType Cdd_Bmp280_GetTemperature(int32_t *TempCentiDegC);

#endif /* CDD_BMP280_H */
