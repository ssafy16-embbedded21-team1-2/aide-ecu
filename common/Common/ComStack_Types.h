#ifndef COMSTACK_TYPES_H_
#define COMSTACK_TYPES_H_

#include "Std_Types.h"

typedef uint8_t  PduIdType;       /* PDU handle: index of a PDU in a module's table */
typedef uint16_t PduLengthType;   /* PDU length in bytes */

typedef struct
{
    uint8_t       *SduDataPtr;    /* payload */
    PduLengthType  SduLength;     /* payload length */
} PduInfoType;

#endif