/*
 * PduR.c
 */

#include "PduR.h"
#include "CanIf.h"
#include "Com.h"

void PduR_CanIfRxIndication(PduIdType RxPduId, const PduInfoType *PduInfoPtr)
{
    Com_RxIndication(RxPduId, PduInfoPtr);
}

void PduR_CanIfTxConfirmation(PduIdType TxPduId)
{
    Com_TxConfirmation(TxPduId);
}

Std_ReturnType PduR_ComTransmit(PduIdType TxPduId, const PduInfoType *PduInfoPtr)
{
    return CanIf_Transmit(TxPduId, PduInfoPtr);
}
