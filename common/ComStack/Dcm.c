/*
 * Dcm.c
 *
 *  Created on: Dec 17, 2026
 *      Author: SSAFY
 *
 *  요청 1개 → 응답 1개. 요청은 받는 즉시 저장만 하고, 응답은 Dcm_MainFunction에서 만든다
 *  (수신 처리 안에서 송신까지 하지 않도록).
 */

#include <stddef.h>
#include "Dcm.h"
#include "PduR.h"

#define DCM_FRAME_LENGTH   8u

volatile uint32_t Dcm_RxCount     = 0u;
volatile uint32_t Dcm_TxOkCount   = 0u;
volatile uint32_t Dcm_TxConfCount = 0u;
volatile uint32_t Dcm_DropCount   = 0u;
volatile uint8_t  Dcm_LastItem    = 0u;
volatile uint8_t  Dcm_LastResult  = 0u;

static uint8_t  Dcm_ReqItem;
static uint8_t  Dcm_ReqPending;      /* 1 = 응답할 요청 있음 */
static uint8_t  Dcm_RespValid;       /* 1 = 응답을 만들었지만 아직 송신 요청 성공 전 */
static uint8_t  Dcm_RespRetryTicks;  /* 송신 재시도한 주기 수 */
static uint8_t  Dcm_Resp[DCM_FRAME_LENGTH];

void Dcm_Init(void)
{
	uint8_t i;

	Dcm_ReqItem        = 0u;
	Dcm_ReqPending     = 0u;
	Dcm_RespValid      = 0u;
	Dcm_RespRetryTicks = 0u;
	for (i = 0u; i < DCM_FRAME_LENGTH; i++)
	{
		Dcm_Resp[i] = 0u;
	}
}

void Dcm_RxIndication(PduIdType RxPduId, const PduInfoType *PduInfoPtr)
{
	(void)RxPduId;   /* PduR이 진단 요청 PDU만 넘겨줌 */

	if ((PduInfoPtr == NULL) || (PduInfoPtr->SduDataPtr == NULL) || (PduInfoPtr->SduLength < 1u))
	{
		return;
	}

	/* 앞 요청에 아직 응답하지 못했으면 새 요청으로 덮음 (요청자는 300 ms 타임아웃 후 다시 묻는다) */
	if ((Dcm_ReqPending != 0u) || (Dcm_RespValid != 0u))
	{
		Dcm_DropCount++;
		Dcm_RespValid = 0u;
	}
	Dcm_ReqItem    = PduInfoPtr->SduDataPtr[0];
	Dcm_ReqPending = 1u;
	Dcm_RxCount++;
}

/* 요청 항목에 맞는 응답 8바이트를 만든다. 패딩·모르는 항목 값은 0x00 */
static void Dcm_BuildResponse(uint8_t item)
{
	uint8_t i;
	uint8_t result = DCM_RESULT_UNSUPPORTED;

	for (i = 0u; i < DCM_FRAME_LENGTH; i++)
	{
		Dcm_Resp[i] = 0u;
	}
	Dcm_Resp[0] = item;

	for (i = 0u; i < DCM_NUM_ITEMS; i++)
	{
		if ((Dcm_ItemCfg[i].item == item) && (Dcm_ItemCfg[i].read != NULL))
		{
			result = Dcm_ItemCfg[i].read(&Dcm_Resp[2]);
			if ((result != DCM_RESULT_OK) && (result != DCM_RESULT_FAULT))
			{
				result = DCM_RESULT_FAULT;
			}
			break;
		}
	}

	Dcm_Resp[1]    = result;
	Dcm_LastItem   = item;
	Dcm_LastResult = result;
}

void Dcm_MainFunction(void)
{
	PduInfoType info;

	if (Dcm_ReqPending != 0u)
	{
		Dcm_ReqPending     = 0u;
		Dcm_BuildResponse(Dcm_ReqItem);
		Dcm_RespValid      = 1u;
		Dcm_RespRetryTicks = 0u;
	}

	if (Dcm_RespValid == 0u)
	{
		return;
	}

	info.SduDataPtr = Dcm_Resp;
	info.SduLength  = DCM_FRAME_LENGTH;
	if (PduR_DcmTransmit(DCM_TX_PDU, &info) == E_OK)
	{
		Dcm_RespValid = 0u;
		Dcm_TxOkCount++;
	}
	else if (++Dcm_RespRetryTicks >= DCM_TX_RETRY_TICKS)
	{
		/* 메일박스가 계속 꽉 참 (상대 노드 없음 등): 요청자 타임아웃 전에 포기 */
		Dcm_RespValid = 0u;
		Dcm_DropCount++;
	}
	else
	{
		/* 다음 주기에 다시 시도 (값은 처음 만든 그대로) */
	}
}

void Dcm_TxConfirmation(PduIdType TxPduId)
{
	(void)TxPduId;
	Dcm_TxConfCount++;
}
