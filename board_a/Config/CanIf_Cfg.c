#include "CanIf.h"

/* PDU number -> CAN ID (CAN matrix). Receive IDs must also be in Can_RxIds[], Can_Cfg.c */

const Can_IdType CanIf_RxCanId[PDU_NUM_RX] =
{
    [PduConf_RxPdu_B_FAN_STATUS]     = 0x340u,
};

const Can_IdType CanIf_TxCanId[PDU_NUM_TX] =
{
    [PduConf_TxPdu_A_FAN_CMD]        = 0x100u,
    [PduConf_TxPdu_A_THERMAL_STATUS] = 0x300u,
};
