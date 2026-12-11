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

/* 7-2 데이터 검사 */
volatile uint32_t CanIfStub_DataErrCount = 0u;   /* 칸 사이 규칙이 틀린 횟수 */
volatile uint32_t CanIfStub_SeqErrCount  = 0u;   /* 순번이 건너뛰거나 겹친 횟수 */
static   uint8_t  CanIfStub_ExpectedSeq  = 0u;   /* 다음에 와야 할 순번 */

/* 7-3 ID별 수신 개수 */
volatile uint32_t CanIfStub_Rx100Count   = 0u;
volatile uint32_t CanIfStub_Rx300Count   = 0u;
volatile uint32_t CanIfStub_RxOtherCount = 0u;   /* 0x100, 0x300 외 (0이어야 함) */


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

    /* 0x100 시험 프레임 규칙 검사: [i] == [0] + i, [0] == 기대 순번 */
    if ((CanId == 0x100u) && (CanDlc == 8u))
    {
        for (i = 1u; i < 8u; i++)
        {
            if (CanSduPtr[i] != (uint8_t)(CanSduPtr[0] + i))
            {
                CanIfStub_DataErrCount++;
                break;                       /* 한 프레임에 한 번만 셈 */
            }
        }

        if (CanSduPtr[0] != CanIfStub_ExpectedSeq)
        {
            CanIfStub_SeqErrCount++;
        }
        CanIfStub_ExpectedSeq = (uint8_t)(CanSduPtr[0] + 1u);
    }

    if (CanId == 0x100u)      { CanIfStub_Rx100Count++;   }
    else if (CanId == 0x300u) { CanIfStub_Rx300Count++;   }
    else                      { CanIfStub_RxOtherCount++; }
    CanIfStub_RxCount++;
}

void CanIf_ControllerBusOff(uint8_t ControllerId)
{
    (void)ControllerId;
    CanIfStub_BusOffCount++;
}
