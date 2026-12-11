/*
 * Pwm_Internal.h
 *
 *  Created on: Dec 11, 2026
 *      Author: SSAFY
 */

#ifndef PWM_INTERNAL_H_
#define PWM_INTERNAL_H_

#include "stm32f1xx.h"
#include "Pwm.h"

struct Pwm_ConfigType_s {
    uint8_t reserved;      /* 2단계에서 채널·주기 칸으로 바꿈 */
};

#endif /* PWM_INTERNAL_H_ */
