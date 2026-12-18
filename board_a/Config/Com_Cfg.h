#ifndef COM_CFG_H_
#define COM_CFG_H_

/* Signal IDs: index of Com_SignalCfg[] in Com_Cfg.c. alive_cnt (byte 7) is filled by Com. */

/* A_FAN_CMD (0x100) */
#define ComConf_ComSignal_CmdDutyTarget      ((Com_SignalIdType)0u)   /* byte 0,   uint8 [%] */

/* A_THERMAL_STATUS (0x300) */
#define ComConf_ComSignal_TempAmbient        ((Com_SignalIdType)1u)   /* byte 0~1, sint16 LE [0.1 degC] */
#define ComConf_ComSignal_StatusDutyTarget   ((Com_SignalIdType)2u)   /* byte 2,   uint8 [%] */
#define ComConf_ComSignal_States             ((Com_SignalIdType)3u)   /* byte 5,   a_state bit 0~3, thermal_state bit 4~7 */
#define ComConf_ComSignal_FaultFlags         ((Com_SignalIdType)4u)   /* byte 6,   bit flags */

/* B_FAN_STATUS (0x340), received */
#define ComConf_ComSignal_FanRpm             ((Com_SignalIdType)5u)   /* byte 0~1, uint16 LE [rpm] */
#define ComConf_ComSignal_FanDutyActual      ((Com_SignalIdType)6u)   /* byte 2,   uint8 [%] */
#define ComConf_ComSignal_FanState           ((Com_SignalIdType)7u)   /* byte 3,   uint8, 0 INIT .. 5 FAILSAFE */
#define ComConf_ComSignal_FanFaultFlags      ((Com_SignalIdType)8u)   /* byte 4,   board B bit flags */
#define ComConf_ComSignal_FanAlive           ((Com_SignalIdType)9u)   /* byte 7,   uint8 */

#define COM_NUM_SIGNALS                      10u

/* Board A calls Com_MainFunctionTx from Task_100ms (right after ThermalCtrl), so every call sends: 1 x 100 ms */
#define COM_TX_PERIOD_TICKS                  1u
#define COM_ALIVE_BYTE                       7u

#endif /* COM_CFG_H_ */
