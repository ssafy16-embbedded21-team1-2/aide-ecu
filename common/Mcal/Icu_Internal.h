/*
 * Icu_Internal.h
 *
 *  Created on: Dec 16, 2026
 *      Author: SSAFY
 */

#ifndef ICU_INTERNAL_H_
#define ICU_INTERNAL_H_

#include "stm32f1xx.h"
#include "Icu.h"

#define ICU_MAX_EDGES_PER_PERIOD   7u     /* 한 주기로 묶을 수 있는 엣지 수 상한 (기록 칸 8개) */

/* 채널 하나의 설정 (타이머 하나에 채널 하나만: 넘침 횟수를 채널마다 센다) */
typedef struct {
    TIM_TypeDef        *timer;            /* 어느 타이머 (TIM2~TIM4) */
    uint8_t             channel;          /* 타이머 입력 번호 1~4 */
    uint16_t            prescaler;        /* 클럭 나누기 → PSC = 값 - 1 (72 → 1 틱 = 1 µs) */
    Icu_ActivationType  edge;             /* 어느 엣지를 잴지 */
    uint8_t             filter;           /* 입력 필터 ICxF 0~15 (클수록 짧은 잡음을 더 거름) */
    uint8_t             edgesPerPeriod;   /* 몇 엣지를 한 주기로 볼지 (1 ~ ICU_MAX_EDGES_PER_PERIOD) */
    Icu_ValueType       minEdgeTicks;     /* 직전 엣지에서 이보다 빨리 온 엣지는 잡음으로 버림 [틱], 0 = 안 버림 */
    uint8_t             irqPriority;      /* NVIC 우선순위 0~15 */
} Icu_ChannelConfigType;

/* 전체 설정 */
struct Icu_ConfigType_s {
    const Icu_ChannelConfigType *channels;   /* 채널 표 주소 */
    uint8_t                      numChannels;
};

#endif /* ICU_INTERNAL_H_ */
