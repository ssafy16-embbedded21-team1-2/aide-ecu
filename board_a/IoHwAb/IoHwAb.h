#ifndef IOHWAB_H
#define IOHWAB_H

/*
 * I/O Hardware Abstraction: ECU signals for the SWCs, independent of the device that measures them.
 * No fault strategy here (R4.0.3 IoHwAb039): bus recovery is in the CDD, debounce is in the SWC.
 */

#include "Std_Types.h"

/* Ambient temperature [0.1 degC]. E_NOT_OK: no valid value now, *TempDeciDegC is not changed. */
Std_ReturnType IoHwAb_AmbientTemp_Get(int16_t *TempDeciDegC);

#endif /* IOHWAB_H */
