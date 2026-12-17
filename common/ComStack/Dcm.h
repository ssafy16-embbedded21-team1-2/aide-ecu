/*
 * Dcm.h
 *
 *  Created on: Dec 17, 2026
 *      Author: SSAFY
 *
 *  Diagnostic Communication Manager (프로젝트 규약 single_frame_v1, UDS 아님).
 *  규약: Confluence "Phase 2-B 능동 CAN 진단 확정 규약 (single_frame_v1, PJT-34)"
 *    요청  byte 0 = diag_item, byte 1~7 = 0x00
 *    응답  byte 0 = diag_item, byte 1 = result(0 OK, 1 FAULT, 2 UNSUPPORTED), byte 2~7 = 값 (리틀 엔디안)
 *  항목별 값은 보드의 Dcm_Cfg.c 표에 등록한 읽기 함수가 채운다.
 */

#ifndef DCM_H_
#define DCM_H_

#include "ComStack_Types.h"

#define DCM_RESULT_OK            0x00u
#define DCM_RESULT_FAULT         0x01u
#define DCM_RESULT_UNSUPPORTED   0x02u

#define DCM_PAYLOAD_LENGTH       6u      /* 응답 byte 2~7 */

/* 항목 읽기 함수: data[0..5]를 채우고 result(OK/FAULT)를 돌려준다. data는 0으로 채워져 들어옴 */
typedef uint8_t (*Dcm_ReadItemFnType)(uint8_t data[DCM_PAYLOAD_LENGTH]);

typedef struct {
    uint8_t            item;     /* diag_item 번호 */
    Dcm_ReadItemFnType read;
} Dcm_ItemConfigType;

#include "Dcm_Cfg.h"

extern const Dcm_ItemConfigType Dcm_ItemCfg[DCM_NUM_ITEMS];

/* 디버그용 */
extern volatile uint32_t Dcm_RxCount;          /* 받은 요청 */
extern volatile uint32_t Dcm_TxOkCount;        /* 응답 송신 요청 성공 */
extern volatile uint32_t Dcm_TxConfCount;      /* 응답 송신 완료 */
extern volatile uint32_t Dcm_DropCount;        /* 응답 못 보내고 버림 (메일박스 계속 꽉 참, 또는 새 요청이 덮음) */
extern volatile uint8_t  Dcm_LastItem;
extern volatile uint8_t  Dcm_LastResult;

void Dcm_Init(void);
void Dcm_MainFunction(void);   /* 10 ms마다: 받은 요청에 응답 */

/* PduR → Dcm */
void Dcm_RxIndication(PduIdType RxPduId, const PduInfoType *PduInfoPtr);
void Dcm_TxConfirmation(PduIdType TxPduId);

#endif /* DCM_H_ */
