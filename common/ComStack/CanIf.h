/*
 * CanIf.h
 *
 *  CAN Interface: CAN ID ↔ PDU 번호 변환, Can 드라이버와 PduR 사이 연결.
 *  콜백(Can → CanIf) 선언은 common/Common/CanIf_Cbk.h.
 */

#ifndef CANIF_H_
#define CANIF_H_

#include "ComStack_Types.h"
#include "Can_GeneralTypes.h"
#include "ComStack_Cfg.h"

/* 보드별 표 (Config/CanIf_Cfg.c) */
extern const Can_IdType CanIf_RxCanId[PDU_NUM_RX];
extern const Can_IdType CanIf_TxCanId[PDU_NUM_TX];

Std_ReturnType CanIf_Transmit(PduIdType TxPduId, const PduInfoType *PduInfoPtr);

/* ---- 프로젝트 확장: 디버거·진단용 카운터 ---- */
extern volatile uint32_t CanIf_RxDropCount;   /* 모르는 ID 또는 DLC != 8 */
extern volatile uint32_t CanIf_BusOffCount;   /* CanIf_ControllerBusOff 호출 횟수 */

#endif /* CANIF_H_ */
