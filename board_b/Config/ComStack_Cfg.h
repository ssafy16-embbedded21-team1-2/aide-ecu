/*
 * ComStack_Cfg.h
 *
 *  PDU 번호표 (보드 B). CanIf, PduR, Com이 같은 번호를 그대로 쓴다 (1:1).
 *  ID·주기·배치는 AIDE CAN 패킷 정의서 통합안 r1 3절.
 */

#ifndef COMSTACK_CFG_H_
#define COMSTACK_CFG_H_

/* 받는 PDU */
#define PduConf_RxPdu_A_FAN_CMD          ((PduIdType)0u)   /* 0x100, 100 ms */
#define PduConf_RxPdu_A_THERMAL_STATUS   ((PduIdType)1u)   /* 0x300, 100 ms */
#define PDU_NUM_RX                       2u

/* 보내는 PDU */
#define PduConf_TxPdu_B_FAN_STATUS       ((PduIdType)0u)   /* 0x340, 100 ms */
#define PDU_NUM_TX                       1u

/* 모든 메시지 DLC 8 (통합안 2절) */
#define COMSTACK_PDU_LENGTH              8u

#endif /* COMSTACK_CFG_H_ */
