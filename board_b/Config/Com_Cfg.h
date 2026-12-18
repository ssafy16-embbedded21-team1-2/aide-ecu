/*
 * Com_Cfg.h
 *
 *  신호 이름표 (보드 B). 인덱스 = Com_Cfg.c 신호 표.
 *  배치는 AIDE CAN 패킷 정의서 통합안 r1 4절(A_FAN_CMD), 6절(B_FAN_STATUS).
 */

#ifndef COM_CFG_H_
#define COM_CFG_H_

/* 받는 신호: A_FAN_CMD (0x100) */
#define ComConf_ComSignal_DutyTarget   ((Com_SignalIdType)0u)   /* byte 0,   uint8,  0~100 % */
#define ComConf_ComSignal_CmdAlive     ((Com_SignalIdType)1u)   /* byte 7,   uint8 */

/* 보내는 신호: B_FAN_STATUS (0x340). alive_cnt(byte 7)는 Com이 채움 */
#define ComConf_ComSignal_FanRpm       ((Com_SignalIdType)2u)   /* byte 0~1, uint16 LE, rpm */
#define ComConf_ComSignal_DutyActual   ((Com_SignalIdType)3u)   /* byte 2,   uint8,  0~100 % */
#define ComConf_ComSignal_FanState     ((Com_SignalIdType)4u)   /* byte 3,   uint8 */
#define ComConf_ComSignal_FaultFlags   ((Com_SignalIdType)5u)   /* byte 4,   uint8, 비트 플래그 */
#define ComConf_ComSignal_VsMv         ((Com_SignalIdType)6u)   /* byte 5~6, uint16 LE, mV, 0xFFFF = 무효 (12/17 합의 #15) */

#define COM_NUM_SIGNALS                7u

/* Com이 주기 송신하는 PDU 수 (Tx PDU 0번부터). 그 뒤 Tx PDU(진단 응답)는 Dcm이 보냄 */
#define COM_NUM_TX_PDU                 1u

/* 송신 주기: Com_MainFunctionTx(10 ms) × 10 = 100 ms */
#define COM_TX_PERIOD_TICKS            10u
/* 주기 메시지의 alive_cnt 위치 (통합안 2절) */
#define COM_ALIVE_BYTE                 7u

#endif /* COM_CFG_H_ */
