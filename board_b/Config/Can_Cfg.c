/*
 * Can_Cfg.c
 *
 *  Created on: Dec 9, 2026
 *      Author: SSAFY
 */


#include "Can_Internal.h"

static const Can_IdType Can_RxIds[CAN_NUM_RX_IDS] = {
	    0x100u,   /* A_FAN_CMD (보드 A → 팬 명령) */
	    0x300u,   /* A_THERMAL_STATUS (보드 A → 온도 상태) */
	    0x681u,   /* DIAG_REQ (RPi → 보드 B 진단 요청) */
};

const Can_ConfigType Can_Config = {
    .btr      = CAN_BTR_TIMING(4u, 15u, 2u, 1u),   /* 500 kbit/s, 샘플 포인트 88.9 % */
	.mcr      = CAN_MCR_ABOM,   /* 버스오프 자동 복구. TXFP 끔 → ID가 낮은 프레임부터 송신 (통합안 r1 9절) */
	.loopback = 0u,             /* 실제 버스. 혼자 시험할 때만 1 */
	.rxIds    = Can_RxIds,
    .numRxIds = CAN_NUM_RX_IDS,
};
