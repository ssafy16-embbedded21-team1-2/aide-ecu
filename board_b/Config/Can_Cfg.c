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
};

const Can_ConfigType Can_Config = {
    .btr      = CAN_BTR_TIMING(4u, 15u, 2u, 1u),   /* 500 kbit/s, 샘플 포인트 88.9 % */
    .mcr      = CAN_MCR_ABOM | CAN_MCR_TXFP,       /* 버스오프 자동 복구, 요청 순서대로 송신 */
    .loopback = 1u,                                /* 3~4단계는 혼자 시험 → 켜 둠 */
    .rxIds    = Can_RxIds,
    .numRxIds = CAN_NUM_RX_IDS,
};
