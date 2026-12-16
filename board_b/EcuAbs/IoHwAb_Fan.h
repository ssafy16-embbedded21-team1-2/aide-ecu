/*
 * IoHwAb_Fan.h
 *
 *  I/O Hardware Abstraction (보드 B 냉각팬).
 *  SWC는 퍼센트·rpm 단위로만 말하고, PWM 채널·듀티 단위(0x8000)는 여기서 감춘다.
 */

#ifndef IOHWAB_FAN_H_
#define IOHWAB_FAN_H_

#include "Std_Types.h"

void     IoHwAb_FanSetDuty(uint8_t DutyPercent);   /* 0~100 %, 넘으면 100으로 자름 */
uint16_t IoHwAb_FanGetRpm(void);                   /* Icu 붙기 전까지 0 */

#endif /* IOHWAB_FAN_H_ */
