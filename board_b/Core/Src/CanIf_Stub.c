/*
 * CanIf_Stub.c
 *
 *  Created on: Dec 10, 2026
 *      Author: SSAFY
 */


/* 임시: CanIf가 생기면 이 파일을 지운다 */
#include "CanIf_Cbk.h"

/* 7단계 루프백 시험에서 디버거로 볼 값들 */
volatile uint32_t  CanIfStub_TxConfCount = 0u;
volatile uint32_t  CanIfStub_RxCount     = 0u;
volatile Can_IdType CanIfStub_LastRxId   = 0u;
volatile uint8_t   CanIfStub_LastRxDlc   = 0u;
volatile uint8_t   CanIfStub_LastRxData[8];
volatile uint32_t  CanIfStub_BusOffCount = 0u;

void CanIf_TxConfirmation(PduIdType CanTxPduId)
{
    (void)CanTxPduId;
    CanIfStub_TxConfCount++;
}

void CanIf_RxIndication(Can_HwHandleType Hrh, Can_IdType CanId,
                        uint8_t CanDlc, const uint8_t *CanSduPtr)
{
    uint8_t i;

    (void)Hrh;
    CanIfStub_LastRxId  = CanId;
    CanIfStub_LastRxDlc = CanDlc;
    for (i = 0u; (i < CanDlc) && (i < 8u); i++)
    {
        CanIfStub_LastRxData[i] = CanSduPtr[i];
    }
    CanIfStub_RxCount++;
}

void CanIf_ControllerBusOff(uint8_t ControllerId)
{
    (void)ControllerId;
    CanIfStub_BusOffCount++;
}
