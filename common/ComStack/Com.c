/*
 * Com.c
 */

#include <stddef.h>
#include "Com_Internal.h"
#include "PduR.h"

#ifndef COM_NUM_TX_PDU
#define COM_NUM_TX_PDU  PDU_NUM_TX   /* 진단이 없는 보드: 모든 Tx PDU가 Com 주기 송신 */
#endif

static uint8_t Com_RxBuf[PDU_NUM_RX][COMSTACK_PDU_LENGTH];
static uint8_t Com_RxUpdated[PDU_NUM_RX];
static uint8_t Com_TxBuf[PDU_NUM_TX][COMSTACK_PDU_LENGTH];
static uint8_t Com_TxAlive[PDU_NUM_TX];
static uint8_t Com_TxTick;

volatile uint32_t Com_TxOkCount   = 0u;
volatile uint32_t Com_TxFailCount = 0u;
volatile uint32_t Com_TxConfCount = 0u;
volatile uint32_t Com_TxConfCountPdu[PDU_NUM_TX];   /* zero-initialised (.bss) */

/* 신호 번호 검사 + 방향 검사를 한곳에서 */
static const Com_SignalConfigType *Com_GetSignal(Com_SignalIdType SignalId, Com_DirectionType dir)
{
    const Com_SignalConfigType *sig;

    if (SignalId >= COM_NUM_SIGNALS)
    {
        return NULL;
    }
    sig = &Com_SignalCfg[SignalId];
    if ((sig->dir != dir) ||
        ((sig->length != 1u) && (sig->length != 2u)) ||
        ((uint32_t)sig->startByte + sig->length > COMSTACK_PDU_LENGTH))
    {
        return NULL;
    }
    if ((dir == COM_DIR_RX) ? (sig->pdu >= PDU_NUM_RX) : (sig->pdu >= PDU_NUM_TX))
    {
        return NULL;
    }
    return sig;
}

void Com_Init(void)
{
    uint8_t p;
    uint8_t i;

    for (p = 0u; p < PDU_NUM_RX; p++)
    {
        for (i = 0u; i < COMSTACK_PDU_LENGTH; i++) { Com_RxBuf[p][i] = 0u; }
        Com_RxUpdated[p] = 0u;
    }
    for (p = 0u; p < PDU_NUM_TX; p++)
    {
        for (i = 0u; i < COMSTACK_PDU_LENGTH; i++) { Com_TxBuf[p][i] = 0u; }   /* 예약 칸 0 (통합안 2절) */
        Com_TxAlive[p] = 0u;
    }
    Com_TxTick = 0u;
}

uint8_t Com_SendSignal(Com_SignalIdType SignalId, const void *SignalDataPtr)
{
    const Com_SignalConfigType *sig = Com_GetSignal(SignalId, COM_DIR_TX);
    uint8_t *buf;

    if ((sig == NULL) || (SignalDataPtr == NULL))
    {
        return COM_SERVICE_NOT_AVAILABLE;
    }
    buf = &Com_TxBuf[sig->pdu][sig->startByte];

    if (sig->length == 1u)
    {
        buf[0] = *(const uint8_t *)SignalDataPtr;
    }
    else
    {
        uint16_t v = *(const uint16_t *)SignalDataPtr;
        buf[0] = (uint8_t)(v & 0xFFu);   /* 리틀 엔디안 */
        buf[1] = (uint8_t)(v >> 8);
    }
    return E_OK;
}

uint8_t Com_ReceiveSignal(Com_SignalIdType SignalId, void *SignalDataPtr)
{
    const Com_SignalConfigType *sig = Com_GetSignal(SignalId, COM_DIR_RX);
    const uint8_t *buf;

    if ((sig == NULL) || (SignalDataPtr == NULL))
    {
        return COM_SERVICE_NOT_AVAILABLE;
    }
    buf = &Com_RxBuf[sig->pdu][sig->startByte];

    if (sig->length == 1u)
    {
        *(uint8_t *)SignalDataPtr = buf[0];
    }
    else
    {
        *(uint16_t *)SignalDataPtr = (uint16_t)((uint16_t)buf[0] | ((uint16_t)buf[1] << 8));
    }
    return E_OK;
}

void Com_RxIndication(PduIdType RxPduId, const PduInfoType *PduInfoPtr)
{
    uint8_t i;

    if ((RxPduId >= PDU_NUM_RX) || (PduInfoPtr == NULL) || (PduInfoPtr->SduDataPtr == NULL))
    {
        return;
    }
    for (i = 0u; (i < COMSTACK_PDU_LENGTH) && (i < PduInfoPtr->SduLength); i++)
    {
        Com_RxBuf[RxPduId][i] = PduInfoPtr->SduDataPtr[i];
    }
    Com_RxUpdated[RxPduId] = 1u;
}

uint8_t Com_GetRxUpdate(PduIdType RxPduId)
{
    uint8_t updated;

    if (RxPduId >= PDU_NUM_RX)
    {
        return 0u;
    }
    updated = Com_RxUpdated[RxPduId];
    Com_RxUpdated[RxPduId] = 0u;
    return updated;
}

void Com_TxConfirmation(PduIdType TxPduId)
{
    Com_TxConfCount++;
    if (TxPduId < PDU_NUM_TX)
    {
        Com_TxConfCountPdu[TxPduId]++;
    }
}

void Com_MainFunctionTx(void)
{
    uint8_t     p;
    PduInfoType info;

    if (++Com_TxTick < COM_TX_PERIOD_TICKS)
    {
        return;
    }
    Com_TxTick = 0u;

    for (p = 0u; p < COM_NUM_TX_PDU; p++)
    {
        Com_TxBuf[p][COM_ALIVE_BYTE] = Com_TxAlive[p];

        info.SduDataPtr = Com_TxBuf[p];
        info.SduLength  = COMSTACK_PDU_LENGTH;

        if (PduR_ComTransmit(p, &info) == E_OK)
        {
            Com_TxAlive[p]++;            /* 송신마다 +1, 255 다음 0 (uint8 넘침) */
            Com_TxOkCount++;
        }
        else
        {
            Com_TxFailCount++;           /* 다음 주기에 같은 alive로 다시 보냄 */
        }
    }
}
