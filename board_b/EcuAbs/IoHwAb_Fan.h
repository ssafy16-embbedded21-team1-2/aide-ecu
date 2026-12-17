/*
 * IoHwAb_Fan.h
 *
 *  I/O Hardware Abstraction (보드 B 냉각팬).
 *  SWC는 퍼센트·rpm 단위로만 말하고, PWM 채널·듀티 단위(0x8000)와 Icu 틱은 여기서 감춘다.
 */

#ifndef IOHWAB_FAN_H_
#define IOHWAB_FAN_H_

#include "Std_Types.h"

#define IOHWAB_FAN_RPM_CALL_PERIOD_MS   10u    /* IoHwAb_FanGetRpm을 부르는 주기 (FanCtrl = Task_10ms) */
#define IOHWAB_FAN_RPM_TIMEOUT_MS      500u    /* 이 시간 동안 새 주기가 없으면 0 rpm */

void     IoHwAb_FanInit(void);                     /* Icu_Init 다음에 한 번: rpm 측정 시작 */
void     IoHwAb_FanSetDuty(uint8_t DutyPercent);   /* 0~100 %, 넘으면 100으로 자름 */
uint16_t IoHwAb_FanGetRpm(void);                   /* 10 ms마다 호출, 멈춤이면 0 */
uint16_t IoHwAb_FanPeekRpm(void);                  /* 디버그용: 계산 없이 마지막 값만 */

#endif /* IOHWAB_FAN_H_ */
