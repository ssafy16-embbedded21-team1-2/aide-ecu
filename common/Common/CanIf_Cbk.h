#ifndef CANIF_CBK_H_
#define CANIF_CBK_H_

#include "ComStack_Types.h"
#include "Can_GeneralTypes.h"

/* AUTOSAR R4.0.3 CanIf 콜백 (Can 드라이버가 부름) */
void CanIf_TxConfirmation(PduIdType CanTxPduId);
void CanIf_RxIndication(Can_HwHandleType Hrh, Can_IdType CanId,
                        uint8_t CanDlc, const uint8_t *CanSduPtr);
void CanIf_ControllerBusOff(uint8_t ControllerId);

#endif /* CANIF_CBK_H_ */