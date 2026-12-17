/*
 * CanIf_Cfg.c
 *
 *  PDU 번호 → CAN ID 표 (보드 B). 인덱스 = ComStack_Cfg.h의 PDU 번호.
 */

#include "CanIf.h"

const Can_IdType CanIf_RxCanId[PDU_NUM_RX] = {
    [PduConf_RxPdu_A_FAN_CMD]        = 0x100u,
    [PduConf_RxPdu_A_THERMAL_STATUS] = 0x300u,
    [PduConf_RxPdu_B_DIAG_REQ]       = 0x681u,
};

const Can_IdType CanIf_TxCanId[PDU_NUM_TX] = {
    [PduConf_TxPdu_B_FAN_STATUS]     = 0x340u,
    [PduConf_TxPdu_B_DIAG_RESP]      = 0x640u,
};
