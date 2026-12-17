/*
 * Dcm_Cfg.h
 *
 *  Created on: Dec 17, 2026
 *      Author: SSAFY
 *
 *  보드 B 진단 설정. 요청 0x681 → 응답 0x640 (진단 확정 규약 2절).
 */

#ifndef DCM_CFG_H_
#define DCM_CFG_H_

#include "ComStack_Cfg.h"

#define DCM_TX_PDU            PduConf_TxPdu_B_DIAG_RESP
#define DCM_NUM_ITEMS         3u
#define DCM_TX_RETRY_TICKS    20u     /* 20 × 10 ms = 200 ms (RPi 응답 대기 300 ms보다 짧게) */

#endif /* DCM_CFG_H_ */
