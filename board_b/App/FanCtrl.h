/*
 * FanCtrl.h
 *
 *  냉각팬 제어 SWC (보드 B).
 *  A_FAN_CMD 수신 규칙·명령 끊김 비상 구동(FAILSAFE)·B_FAN_STATUS 신호 갱신.
 *  기준: AIDE CAN 패킷 정의서 통합안 r1 7·8절, 2026-12-16 비상 구동 세부 결정.
 */

#ifndef FANCTRL_H_
#define FANCTRL_H_

#include "Std_Types.h"

/* fan_state (0x340 byte 3) */
#define FAN_STATE_INIT       0u
#define FAN_STATE_STOP       1u
#define FAN_STATE_RUN        2u
#define FAN_STATE_FAULT      3u
#define FAN_STATE_TEST       4u
#define FAN_STATE_FAILSAFE   5u   /* 제안값 (12/16), 팀 확정 필요 */

/* fault_flags (0x340 byte 4), 비트 n-1 = 고장 코드 n */
#define FAN_FAULT_NO_ROTATION     0x01u
#define FAN_FAULT_RPM_DEVIATION   0x02u
#define FAN_FAULT_CMD_TIMEOUT     0x04u
#define FAN_FAULT_CAN_BUS_OFF     0x08u

void FanCtrl_Init(void);
void FanCtrl_MainFunction(void);   /* 10 ms 주기, Can_MainFunction_Read 다음 */

/* ---- 디버거 확인용 ---- */
extern volatile uint8_t  FanCtrl_State;
extern volatile uint8_t  FanCtrl_AppliedDuty;
extern volatile uint8_t  FanCtrl_FaultFlags;
extern volatile uint32_t FanCtrl_InvalidCmdCount;   /* 듀티 > 100, alive 반복 */
extern volatile uint32_t FanCtrl_AliveSkipCount;    /* alive 건너뜀 (받아들임) */

#endif /* FANCTRL_H_ */
