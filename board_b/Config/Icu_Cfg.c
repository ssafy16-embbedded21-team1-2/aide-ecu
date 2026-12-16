/*
 * Icu_Cfg.c
 *
 *  Created on: Dec 16, 2026
 *      Author: SSAFY
 */

#include "Icu_Internal.h"

/* 채널 표: 인덱스 = Icu_Cfg.h의 이름표 */
static const Icu_ChannelConfigType Icu_ChannelCfg[ICU_NUM_CHANNELS] = {
    [IcuConf_IcuChannel_Hall] = {
        .timer          = TIM4,                          /* TIM2는 HAL 시간 기준이라 못 씀 */
        .channel        = 1u,                            /* TIM4_CH1 = PB6 (리맵 없음) */
        .prescaler      = (uint16_t)(72000000u / ICU_HALL_TICK_HZ),   /* 72 → 1 µs */
        .edge           = ICU_FALLING_EDGE,              /* 자석이 오면 출력 Low */
        .filter         = 15u,                           /* 가장 강한 필터: 약 3.6 µs보다 짧은 잡음 무시 */
        .edgesPerPeriod = ICU_HALL_PULSES_PER_REV,       /* 한 바퀴 = 자석 개수만큼의 엣지 */
        .minEdgeTicks   = (ICU_HALL_MIN_EDGE_US * (ICU_HALL_TICK_HZ / 1000000u)),   /* 실측: 2.4~3.7 ms 가짜 엣지 (12/16) */
        .irqPriority    = 10u,                           /* SysTick(15)보다 높음 */
    },
};

const Icu_ConfigType Icu_Config = {
    .channels    = Icu_ChannelCfg,
    .numChannels = ICU_NUM_CHANNELS,
};
