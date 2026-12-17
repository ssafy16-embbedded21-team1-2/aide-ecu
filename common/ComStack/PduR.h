/*
 * PduR.h
 *
 *  PDU Router: CanIf와 Com 사이에서 PDU를 넘겨준다.
 *  이 프로젝트는 버스가 하나뿐이라 PDU 번호가 1:1 (ComStack_Cfg.h).
 */

#ifndef PDUR_H_
#define PDUR_H_

#include "ComStack_Types.h"

/* CanIf → PduR */
void           PduR_CanIfRxIndication(PduIdType RxPduId, const PduInfoType *PduInfoPtr);
void           PduR_CanIfTxConfirmation(PduIdType TxPduId);

/* Com → PduR */
Std_ReturnType PduR_ComTransmit(PduIdType TxPduId, const PduInfoType *PduInfoPtr);

#endif /* PDUR_H_ */
