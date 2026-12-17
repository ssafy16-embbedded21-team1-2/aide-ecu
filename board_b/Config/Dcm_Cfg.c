/*
 * Dcm_Cfg.c
 *
 *  Created on: Dec 17, 2026
 *      Author: SSAFY
 *
 *  diag_item 번호 → 읽기 함수 (보드 B). 값 정의는 2026-12-17 팀 합의 (FanDiag.h).
 */

#include "Dcm.h"
#include "FanDiag.h"

const Dcm_ItemConfigType Dcm_ItemCfg[DCM_NUM_ITEMS] = {
    { 0x01u, FanDiag_ReadIdentityBoot },   /* IDENTITY_BOOT */
    { 0x02u, FanDiag_ReadCanHealth },      /* CAN_HEALTH */
    { 0x03u, FanDiag_ReadFanSelfCheck },   /* FAN_HW_SELFCHECK */
};
