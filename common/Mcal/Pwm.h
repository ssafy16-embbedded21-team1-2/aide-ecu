/*
 * Pwm.h
 *
 *  Created on: Dec 11, 2026
 *      Author: SSAFY
 */

#ifndef PWM_H_
#define PWM_H_

#include "Std_Types.h"

/* ---- AUTOSAR R4.0.3 Pwm 타입 ---- */
typedef uint8_t  Pwm_ChannelType;     /* 채널 번호 (설정 표의 인덱스) */
typedef uint16_t Pwm_PeriodType;      /* 주기 (타이머 틱). F103 타이머가 16비트 */

typedef enum {
    PWM_LOW = 0u,                     /* 출력 Low */
    PWM_HIGH                          /* 출력 High */
} Pwm_OutputStateType;

typedef enum {
    PWM_VARIABLE_PERIOD = 0u,         /* 주기·듀티 모두 바꿀 수 있음 */
    PWM_FIXED_PERIOD,                 /* 듀티만 바꿀 수 있음 ← 이 프로젝트 */
    PWM_FIXED_PERIOD_SHIFTED          /* 주기 고정 + 위상 이동 */
} Pwm_ChannelClassType;

/* 듀티 단위: 0x0000 = 0 %, 0x8000 = 100 % */
#define PWM_DUTY_0_PERCENT     ((uint16_t)0x0000u)
#define PWM_DUTY_100_PERCENT   ((uint16_t)0x8000u)

typedef struct Pwm_ConfigType_s Pwm_ConfigType;

#include "Pwm_Cfg.h"

extern const Pwm_ConfigType Pwm_Config;

/* ---- API ---- */
void                Pwm_Init(const Pwm_ConfigType *ConfigPtr);
void                Pwm_SetDutyCycle(Pwm_ChannelType ChannelNumber, uint16_t DutyCycle);
void                Pwm_SetOutputToIdle(Pwm_ChannelType ChannelNumber);
Pwm_OutputStateType Pwm_GetOutputState(Pwm_ChannelType ChannelNumber);

#endif /* PWM_H_ */
