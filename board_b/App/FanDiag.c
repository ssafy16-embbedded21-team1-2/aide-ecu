/*
 * FanDiag.c
 *
 *  Created on: Dec 17, 2026
 *      Author: SSAFY
 *
 *  AUTOSAR라면 Dcm → RTE → SWC 포트로 읽지만, 이 프로젝트는 RTE 없이 각 모듈 값을 직접 읽는다.
 *  CAN 에러 카운터는 Can_GetErrorStatus(MCAL 확장)로 읽는다 (원래는 CanIf/CanSM 경유).
 */

#include "stm32f1xx.h"
#include "FanDiag.h"
#include "FanCtrl.h"
#include "IoHwAb_Fan.h"
#include "Com.h"
#include "Can.h"
#include "Mcu.h"

static uint8_t FanDiag_ResetReason;

static void FanDiag_PutU16(uint8_t *p, uint16_t v)
{
	p[0] = (uint8_t)(v & 0xFFu);   /* 리틀 엔디안 */
	p[1] = (uint8_t)(v >> 8);
}

void FanDiag_Init(void)
{
	Mcu_RawResetType raw = Mcu_GetResetRawValue();
	uint8_t          r   = 0u;

	if ((raw & RCC_CSR_PORRSTF)  != 0u) { r |= 0x01u; }
	if ((raw & RCC_CSR_PINRSTF)  != 0u) { r |= 0x02u; }
	if ((raw & RCC_CSR_SFTRSTF)  != 0u) { r |= 0x04u; }
	if ((raw & RCC_CSR_IWDGRSTF) != 0u) { r |= 0x08u; }
	if ((raw & RCC_CSR_WWDGRSTF) != 0u) { r |= 0x10u; }
	if ((raw & RCC_CSR_LPWRRSTF) != 0u) { r |= 0x20u; }
	FanDiag_ResetReason = r;
}

uint8_t FanDiag_ReadIdentityBoot(uint8_t data[DCM_PAYLOAD_LENGTH])
{
	FanDiag_PutU16(&data[0], FANDIAG_BOOT_COUNTER_NA);
	data[2] = FanDiag_ResetReason;
	FanDiag_PutU16(&data[3], FANDIAG_FW_BUILD_TAG);
	data[5] = FANDIAG_CAPABILITIES;
	return DCM_RESULT_OK;
}

uint8_t FanDiag_ReadCanHealth(uint8_t data[DCM_PAYLOAD_LENGTH])
{
	Can_ErrorStatusType err = {0};
	uint32_t            fail;

	(void)Can_GetErrorStatus(CanConf_CanController_0, &err);
	fail = Com_TxFailCount;

	data[0] = err.tec;
	data[1] = err.rec;
	data[2] = err.lastErrorCode;
	data[3] = (fail > 0xFFu) ? 0xFFu : (uint8_t)fail;
	FanDiag_PutU16(&data[4], FanCtrl_GetCmdAgeTicks());

	return ((err.state == CAN_ERRSTATE_PASSIVE) || (err.state == CAN_ERRSTATE_BUSOFF))
	       ? DCM_RESULT_FAULT : DCM_RESULT_OK;
}

uint8_t FanDiag_ReadFanSelfCheck(uint8_t data[DCM_PAYLOAD_LENGTH])
{
	uint8_t  duty = FanCtrl_AppliedDuty;
	uint16_t rpm  = IoHwAb_FanPeekRpm();

	FanDiag_PutU16(&data[0], (uint16_t)duty);
	FanDiag_PutU16(&data[2], rpm);
	data[4] = (rpm  != 0u) ? 1u : 0u;
	data[5] = (duty != 0u) ? 1u : 0u;

	return ((FanCtrl_FaultFlags & FAN_FAULT_NO_ROTATION) != 0u) ? DCM_RESULT_FAULT : DCM_RESULT_OK;
}
