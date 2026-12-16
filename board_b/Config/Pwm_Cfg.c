/*
 * Pwm_Cfg.c
 *
 *  Created on: Dec 11, 2026
 *      Author: SSAFY
 */

#include "Pwm_Internal.h"

/* 채널 표: 인덱스 = Pwm_Cfg.h의 이름표 */
static const Pwm_ChannelConfigType Pwm_ChannelCfg[PWM_NUM_CHANNELS] = {
    [PwmConf_PwmChannel_Fan] = {
        .timer        = TIM1,
        .channel      = 1u,                    /* TIM1_CH1 = PA8 */
        .channelClass = PWM_FIXED_PERIOD,      /* 듀티만 바꿈 */
        .prescaler    = 1u,                    /* 72 MHz 그대로 */
        .period       = 3600u,                 /* 72 MHz / 3600 = 20 kHz (11/26 동작 확인 값) */
        .defaultDuty  = PWM_DUTY_0_PERCENT,    /* 명령 오기 전에는 정지 */
        .polarity     = PWM_HIGH,              /* High = OD 놓음 → 풀업 5 V → 모터 켜짐 */
        .idleState    = PWM_LOW,               /* 안전 정지 = 모터 꺼짐 */
    },
};

const Pwm_ConfigType Pwm_Config = {
    .channels    = Pwm_ChannelCfg,
    .numChannels = PWM_NUM_CHANNELS,
};
