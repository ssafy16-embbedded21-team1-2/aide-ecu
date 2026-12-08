#ifndef STD_TYPES_H
#define STD_TYPES_H

#include <stdint.h>

typedef uint8_t Std_ReturnType;

/* E_OK and StatusType are shared with the OSEK/AUTOSAR OS (OSEK compliance) */
#ifndef STATUSTYPEDEFINED
#define STATUSTYPEDEFINED
#define E_OK            0x00u
typedef uint8_t StatusType;
#endif
#define E_NOT_OK        0x01u

#define STD_HIGH        0x01u
#define STD_LOW         0x00u

#define STD_ON          1u
#define STD_OFF         0u

#endif /* STD_TYPES_H */
