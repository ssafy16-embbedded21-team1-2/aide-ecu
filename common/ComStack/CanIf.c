/*
 * CanIf.c
 *
 *  받기: Can → CanIf_RxIndication → (ID로 PDU 번호 찾기, DLC 검사) → PduR
 *  보내기: PduR → CanIf_Transmit → (PDU 번호로 ID 찾기) → Can_Write
 */

#include <stddef.h>
#include "CanIf.h"
#include "CanIf_Cbk.h"
#include "Can.h"
#include "PduR.h"

volatile uint32_t CanIf_RxDropCount = 0u;
volatile uint32_t CanIf_BusOffCount = 0u;

void CanIf_RxIndication(Can_HwHandleType Hrh, Can_IdType CanId,
                        uint8_t CanDlc, const uint8_t *CanSduPtr)
{
    PduIdType   pdu;
    PduInfoType info;

    (void)Hrh;   /* 수신 객체가 FIFO0 하나뿐 */

    if (CanSduPtr == NULL)
    {
        return;
    }

    /* CAN ID → PDU 번호 */
    for (pdu = 0u; pdu < PDU_NUM_RX; pdu++)
    {
        if (CanIf_RxCanId[pdu] == CanId)
        {
            break;
        }
    }

    /* 모르는 ID, 또는 DLC 8이 아니면 버림 (통합안 8절) */
    if ((pdu >= PDU_NUM_RX) || (CanDlc != COMSTACK_PDU_LENGTH))
    {
        CanIf_RxDropCount++;
        return;
    }

    info.SduDataPtr = (uint8_t *)CanSduPtr;   /* 위층은 읽기만 함 */
    info.SduLength  = CanDlc;
    PduR_CanIfRxIndication(pdu, &info);
}

Std_ReturnType CanIf_Transmit(PduIdType TxPduId, const PduInfoType *PduInfoPtr)
{
    Can_PduType canPdu;

    if ((PduInfoPtr == NULL) || (TxPduId >= PDU_NUM_TX) ||
        (PduInfoPtr->SduLength > COMSTACK_PDU_LENGTH))
    {
        return E_NOT_OK;
    }

    canPdu.swPduHandle = TxPduId;   /* 송신 완료 때 그대로 돌아옴 */
    canPdu.length      = (uint8_t)PduInfoPtr->SduLength;
    canPdu.id          = CanIf_TxCanId[TxPduId];
    canPdu.sdu         = PduInfoPtr->SduDataPtr;

    /* Can_Write는 메일박스로 바로 복사하므로 호출 뒤 버퍼를 바꿔도 됨 */
    return (Can_Write(CanConf_CanHardwareObject_Tx, &canPdu) == CAN_OK) ? E_OK : E_NOT_OK;
}
/* TODO: 같은 주기에 PDU 2개를 보내면 앞 PDU의 송신 완료가 사라짐 (12/16 루프백 시험에서 발견).
 *       Can_TxPduHandle[mb] 덮어쓰기 의심. 진단 응답(0x640) 추가 전에 확인할 것 */
void CanIf_TxConfirmation(PduIdType CanTxPduId)
{
    if (CanTxPduId < PDU_NUM_TX)
    {
        PduR_CanIfTxConfirmation(CanTxPduId);
    }
}

void CanIf_ControllerBusOff(uint8_t ControllerId)
{
    (void)ControllerId;
    CanIf_BusOffCount++;   /* 복구는 하드웨어 ABOM. fault_flags 기록은 SWC에서 (통합안 8절) */
}
