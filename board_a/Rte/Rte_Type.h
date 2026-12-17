#ifndef RTE_TYPE_H
#define RTE_TYPE_H

/* Application data types shared by the SWCs (in AUTOSAR: generated from the port interfaces) */

#include "Std_Types.h"

typedef uint8_t AmbientTempStatusType;
#define AMBIENT_TEMP_INIT           ((AmbientTempStatusType)0U)     /* no valid value yet since boot */
#define AMBIENT_TEMP_VALID          ((AmbientTempStatusType)1U)
#define AMBIENT_TEMP_FAULT          ((AmbientTempStatusType)2U)     /* TEMP_SENSOR fault confirmed */

#define AMBIENT_TEMP_INVALID_VALUE  ((int16_t)0x7FFF)               /* same as temp_ambient in the CAN matrix */

/* Value and status travel as one element, so a reader never mixes two periods */
typedef struct
{
    int16_t               ValueDeciDegC;    /* [0.1 degC], AMBIENT_TEMP_INVALID_VALUE unless VALID */
    AmbientTempStatusType Status;
} AmbientTempType;

#endif /* RTE_TYPE_H */
