/*
 * Can_Internal.h
 *
 *  Created on: Dec 9, 2026
 *      Author: SSAFY
 */

#ifndef CAN_INTERNAL_H_
#define CAN_INTERNAL_H_

#include "stm32f1xx.h"
#include "Can.h"

/* 사람이 쓰는 값(1부터)을 레지스터 값(값 - 1)으로 바꿔 BTR 한 칸으로 합친다 */
#define CAN_BTR_TIMING(prescaler, bs1, bs2, sjw)          \
    ( (((uint32_t)(prescaler) - 1u) << CAN_BTR_BRP_Pos) | \
      (((uint32_t)(bs1)       - 1u) << CAN_BTR_TS1_Pos) | \
      (((uint32_t)(bs2)       - 1u) << CAN_BTR_TS2_Pos) | \
      (((uint32_t)(sjw)       - 1u) << CAN_BTR_SJW_Pos) )

struct Can_ConfigType_s {
    uint32_t          btr;       /* 비트 타이밍 (BTR 레지스터 값) */
    uint32_t          mcr;       /* 동작 옵션 (ABOM, TXFP 등) */
    uint8_t           loopback;  /* 1 = 루프백 시험 모드 */
    const Can_IdType *rxIds;     /* 받을 ID 목록 */
    uint8_t           numRxIds;  /* 목록 길이 */
};

#endif /* CAN_INTERNAL_H_ */
