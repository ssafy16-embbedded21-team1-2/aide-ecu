/*
 * Can_GeneralTypes.h
 *
 *  Created on: Dec 9, 2026
 *      Author: SSAFY
 */

#ifndef CAN_GENERALTYPES_H_
#define CAN_GENERALTYPES_H_

#include "ComStack_Types.h"

typedef uint16_t Can_IdType;        /* standard 11-bit ID only */
typedef uint8_t  Can_HwHandleType;  /* hardware object handle (HTH/HRH) */

typedef struct
{
    PduIdType   swPduHandle;   /* which PDU this is, given back in TxConfirmation */
    uint8_t     length;        /* DLC, 0..8 */
    Can_IdType  id;            /* CAN ID */
    uint8_t    *sdu;           /* payload */
} Can_PduType;

typedef enum
{
    CAN_T_START = 0u,
    CAN_T_STOP,
    CAN_T_SLEEP,
    CAN_T_WAKEUP
} Can_StateTransitionType;

typedef enum
{
    CAN_OK = 0u,
    CAN_NOT_OK,
    CAN_BUSY
} Can_ReturnType;

#endif /* CAN_GENERALTYPES_H_ */
