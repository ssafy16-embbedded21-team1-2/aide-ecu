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

/* 채널 하나의 설정 */
typedef struct {
    TIM_TypeDef          *timer;          /* 어느 타이머 (TIM1 등) */
    uint8_t               channel;        /* 타이머 출력 번호 1~4 */
    Pwm_ChannelClassType  channelClass;   /* 주기 고정 / 가변 */
    uint16_t              prescaler;      /* 클럭 나누기 (1 = 안 나눔) → PSC = 값 - 1 */
    Pwm_PeriodType        period;         /* 한 주기의 틱 수 → ARR = 값 - 1 */
    uint16_t              defaultDuty;    /* 초기 듀티 (0x0000 ~ 0x8000) */
    Pwm_OutputStateType   polarity;       /* 유효 레벨 (PWM_HIGH = 듀티 동안 High) */
    Pwm_OutputStateType   idleState;      /* SetOutputToIdle 때 레벨 */
} Pwm_ChannelConfigType;

/* 전체 설정 */
struct Pwm_ConfigType_s {
    const Pwm_ChannelConfigType *channels;   /* 채널 표 주소 */
    uint8_t                      numChannels;
};
#endif /* PWM_INTERNAL_H_ */
