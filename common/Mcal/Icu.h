/*
 * Icu.h
 *
 *  Created on: Dec 16, 2026
 *      Author: SSAFY
 *
 *  Input Capture Unit (AUTOSAR R4.0.3 Icu 중 신호 측정: 주기 시간만).
 *  인터럽트 함수(TIMx_IRQHandler)는 여기서 만들지 않는다.
 *  보드마다 타이머 쓰임이 달라서(보드 A는 TIM4 = HAL 시간 기준) 보드의 stm32f1xx_it.c가 Icu_Isr()를 부른다.
 */

#ifndef ICU_H_
#define ICU_H_

#include "Std_Types.h"

/* ---- AUTOSAR R4.0.3 Icu 타입 ---- */
typedef uint8_t  Icu_ChannelType;     /* 채널 번호 (설정 표의 인덱스) */
typedef uint32_t Icu_ValueType;       /* 시간 값 [틱] */

typedef enum {
    ICU_RISING_EDGE = 0u,             /* Low → High */
    ICU_FALLING_EDGE,                 /* High → Low ← 홀 센서: 자석이 오면 Low */
    ICU_BOTH_EDGES                    /* F103 범용 타이머는 지원 안 함 (Init에서 그 채널을 건너뜀) */
} Icu_ActivationType;

typedef enum {
    ICU_IDLE = 0u,                    /* 지난번 읽은 뒤 새 측정 없음 */
    ICU_ACTIVE                        /* 새 측정 완료 (읽으면 IDLE로 돌아감) */
} Icu_InputStateType;

typedef struct Icu_ConfigType_s Icu_ConfigType;

#include "Icu_Cfg.h"

extern const Icu_ConfigType Icu_Config;

/* ---- API ---- */
void               Icu_Init(const Icu_ConfigType *ConfigPtr);
void               Icu_StartSignalMeasurement(Icu_ChannelType Channel);   /* 측정 시작 (이전 기록은 지움) */
void               Icu_StopSignalMeasurement(Icu_ChannelType Channel);
Icu_ValueType      Icu_GetTimeElapsed(Icu_ChannelType Channel);           /* 마지막 주기 [틱], 측정 전이면 0 */
Icu_InputStateType Icu_GetInputState(Icu_ChannelType Channel);

/* 확장 (AUTOSAR 밖): minEdgeTicks로 버린 엣지 수. 센서 상태 진단용 */
uint32_t           Icu_GetRejectedEdges(Icu_ChannelType Channel);

/* 보드의 TIMx_IRQHandler에서 호출 */
void               Icu_Isr(Icu_ChannelType Channel);

#endif /* ICU_H_ */
