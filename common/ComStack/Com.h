/*
 * Com.h
 *
 *  Communication: PDU 버퍼와 신호(바이트 위치) 읽기/쓰기, 주기 송신.
 *  수신 규칙(듀티 범위, alive 반복, 타임아웃) 판단은 SWC가 한다.
 */

#ifndef COM_H_
#define COM_H_

#include "ComStack_Types.h"
#include "ComStack_Cfg.h"

typedef uint8_t Com_SignalIdType;

#define COM_SERVICE_NOT_AVAILABLE   0x80u   /* AUTOSAR Com 반환값 */

#include "Com_Cfg.h"

void    Com_Init(void);
void    Com_MainFunctionTx(void);   /* 10 ms 주기 */

/* SignalDataPtr: 1바이트 신호는 uint8_t*, 2바이트 신호는 uint16_t* */
uint8_t Com_SendSignal(Com_SignalIdType SignalId, const void *SignalDataPtr);
uint8_t Com_ReceiveSignal(Com_SignalIdType SignalId, void *SignalDataPtr);

/* PduR → Com */
void    Com_RxIndication(PduIdType RxPduId, const PduInfoType *PduInfoPtr);
void    Com_TxConfirmation(PduIdType TxPduId);

/* ---- 프로젝트 확장 ---- */
/* 마지막 호출 뒤 새 프레임을 받았으면 1을 돌려주고 표시를 지움 */
uint8_t Com_GetRxUpdate(PduIdType RxPduId);

extern volatile uint32_t Com_TxOkCount;     /* PduR_ComTransmit E_OK */
extern volatile uint32_t Com_TxFailCount;   /* 메일박스 꽉 참 등 */
extern volatile uint32_t Com_TxConfCount;   /* 송신 완료 */
/* Tx confirmations per Com Tx PDU (index = TxPduId). Their sum equals Com_TxConfCount, except for
 * confirmations of a PDU number >= PDU_NUM_TX, which are only counted in Com_TxConfCount. */
extern volatile uint32_t Com_TxConfCountPdu[PDU_NUM_TX];

#endif /* COM_H_ */
