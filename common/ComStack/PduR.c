/*
 * PduR.c
 */

#include "PduR.h"
#include "CanIf.h"
#include "Com.h"
#ifdef PDUR_DCM_RX_PDU
#include "Dcm.h"
#endif

void PduR_CanIfRxIndication(PduIdType RxPduId, const PduInfoType *PduInfoPtr)
{
#ifdef PDUR_DCM_RX_PDU
    if (RxPduId == PDUR_DCM_RX_PDU)
    {
        Dcm_RxIndication(RxPduId, PduInfoPtr);
        return;
    }
#endif
    Com_RxIndication(RxPduId, PduInfoPtr);
}

void PduR_CanIfTxConfirmation(PduIdType TxPduId)
{
#ifdef PDUR_DCM_TX_PDU
    if (TxPduId == PDUR_DCM_TX_PDU)
    {
        Dcm_TxConfirmation(TxPduId);
        return;
    }
#endif
    Com_TxConfirmation(TxPduId);
}

Std_ReturnType PduR_ComTransmit(PduIdType TxPduId, const PduInfoType *PduInfoPtr)
{
    return CanIf_Transmit(TxPduId, PduInfoPtr);
}

Std_ReturnType PduR_DcmTransmit(PduIdType TxPduId, const PduInfoType *PduInfoPtr)
{
    return CanIf_Transmit(TxPduId, PduInfoPtr);
}
