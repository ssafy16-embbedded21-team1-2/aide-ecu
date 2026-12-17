#include "Com_Internal.h"

const Com_SignalConfigType Com_SignalCfg[COM_NUM_SIGNALS] =
{
    /* A_FAN_CMD (0x100) */
    [ComConf_ComSignal_CmdDutyTarget]    = { COM_DIR_TX, PduConf_TxPdu_A_FAN_CMD,        0u, 1u },

    /* A_THERMAL_STATUS (0x300). Bytes 3~4 are reserved and stay 0 (Com_Init). */
    [ComConf_ComSignal_TempAmbient]      = { COM_DIR_TX, PduConf_TxPdu_A_THERMAL_STATUS, 0u, 2u },
    [ComConf_ComSignal_StatusDutyTarget] = { COM_DIR_TX, PduConf_TxPdu_A_THERMAL_STATUS, 2u, 1u },
    [ComConf_ComSignal_States]           = { COM_DIR_TX, PduConf_TxPdu_A_THERMAL_STATUS, 5u, 1u },
    [ComConf_ComSignal_FaultFlags]       = { COM_DIR_TX, PduConf_TxPdu_A_THERMAL_STATUS, 6u, 1u },
};
