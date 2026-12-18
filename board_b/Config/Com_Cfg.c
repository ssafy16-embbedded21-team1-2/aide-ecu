/*
 * Com_Cfg.c
 *
 *  신호 표 (보드 B). 인덱스 = Com_Cfg.h의 신호 이름표.
 */

#include "Com_Internal.h"

const Com_SignalConfigType Com_SignalCfg[COM_NUM_SIGNALS] = {
    /* A_FAN_CMD (0x100) */
    [ComConf_ComSignal_DutyTarget] = { COM_DIR_RX, PduConf_RxPdu_A_FAN_CMD,    0u, 1u },
    [ComConf_ComSignal_CmdAlive]   = { COM_DIR_RX, PduConf_RxPdu_A_FAN_CMD,    7u, 1u },

    /* B_FAN_STATUS (0x340) */
    [ComConf_ComSignal_FanRpm]     = { COM_DIR_TX, PduConf_TxPdu_B_FAN_STATUS, 0u, 2u },
    [ComConf_ComSignal_DutyActual] = { COM_DIR_TX, PduConf_TxPdu_B_FAN_STATUS, 2u, 1u },
    [ComConf_ComSignal_FanState]   = { COM_DIR_TX, PduConf_TxPdu_B_FAN_STATUS, 3u, 1u },
    [ComConf_ComSignal_FaultFlags] = { COM_DIR_TX, PduConf_TxPdu_B_FAN_STATUS, 4u, 1u },
    [ComConf_ComSignal_VsMv]       = { COM_DIR_TX, PduConf_TxPdu_B_FAN_STATUS, 5u, 2u },
};
