/*
 * Pwm.c
 *
 *  Created on: Dec 11, 2026
 *      Author: SSAFY
 */

#include <stddef.h>
#include "Pwm_Internal.h"

#define PWM_DUTY_SHIFT          15u                                     /* 0x8000 = 2^15 = 100 % */

/* 출력 비교 모드 (RM0008 TIMx_CCMR1 OC1M) */
#define PWM_OCM_FROZEN          (0u)                                    /* 000 */
#define PWM_OCM_FORCE_INACTIVE  (TIM_CCMR1_OC1M_2)                      /* 100 */
#define PWM_OCM_FORCE_ACTIVE    (TIM_CCMR1_OC1M_2 | TIM_CCMR1_OC1M_0)   /* 101 */
#define PWM_OCM_PWM1            (TIM_CCMR1_OC1M_2 | TIM_CCMR1_OC1M_1)   /* 110 */

static const Pwm_ConfigType *Pwm_CfgPtr = NULL;   /* Init 이후 다른 API가 설정 표를 찾을 때 사용 */

/* ------------------------------------------------------------------ */
/* 도우미 함수                                                          */
/* ------------------------------------------------------------------ */

/* 타이머마다 클럭 비트와 버스가 달라서 한곳에 모음 */
static void Pwm_EnableTimerClock(const TIM_TypeDef *tim)
{
	volatile uint32_t dummy;

	if (tim == TIM1)      { RCC->APB2ENR |= RCC_APB2ENR_TIM1EN; dummy = RCC->APB2ENR; }
	else if (tim == TIM2) { RCC->APB1ENR |= RCC_APB1ENR_TIM2EN; dummy = RCC->APB1ENR; }
	else if (tim == TIM3) { RCC->APB1ENR |= RCC_APB1ENR_TIM3EN; dummy = RCC->APB1ENR; }
	else if (tim == TIM4) { RCC->APB1ENR |= RCC_APB1ENR_TIM4EN; dummy = RCC->APB1ENR; }
	else                  { return; }

	(void)dummy;          /* 클럭이 반영될 때까지 한 번 읽음 */
}

/* 채널 번호 검사를 한곳에서: Init 전, 범위 밖, 잘못된 설정이면 NULL */
static const Pwm_ChannelConfigType *Pwm_GetChannel(Pwm_ChannelType ChannelNumber)
{
	const Pwm_ChannelConfigType *cfg;

	if ((Pwm_CfgPtr == NULL) || (ChannelNumber >= Pwm_CfgPtr->numChannels))
	{
		return NULL;
	}
	cfg = &Pwm_CfgPtr->channels[ChannelNumber];
	if ((cfg->timer == NULL) || (cfg->channel < 1u) || (cfg->channel > 4u))
	{
		return NULL;
	}
	return cfg;
}

/* CCR1~CCR4는 주소가 4바이트씩 이어져 있음 (RM0008 TIM1 레지스터 맵) */
static volatile uint32_t *Pwm_GetCcr(TIM_TypeDef *tim, uint8_t channel)
{
	return &tim->CCR1 + (channel - 1u);
}

/* 채널 1·2 = CCMR1, 3·4 = CCMR2. shift = 그 안의 위치 (0 또는 8) */
static volatile uint32_t *Pwm_GetCcmr(TIM_TypeDef *tim, uint8_t channel, uint32_t *shift)
{
	*shift = ((uint32_t)(channel - 1u) & 1u) * 8u;
	return (channel <= 2u) ? &tim->CCMR1 : &tim->CCMR2;
}

/* 해당 채널의 출력 모드(OCxM)만 바꿈. 다른 비트(프리로드 등)는 그대로 */
static void Pwm_SetOcMode(const Pwm_ChannelConfigType *cfg, uint32_t mode)
{
	uint32_t shift;
	volatile uint32_t *ccmr = Pwm_GetCcmr(cfg->timer, cfg->channel, &shift);

	*ccmr = (*ccmr & ~(TIM_CCMR1_OC1M << shift)) | (mode << shift);
}

/* 듀티(0x0000~0x8000) → CCR. 100 %면 CCR = period(= ARR + 1) → 계속 High */
static uint32_t Pwm_DutyToCcr(Pwm_PeriodType period, uint16_t duty)
{
	if (duty > PWM_DUTY_100_PERCENT)
	{
		duty = PWM_DUTY_100_PERCENT;
	}
	return ((uint32_t)period * duty) >> PWM_DUTY_SHIFT;
}

/* ------------------------------------------------------------------ */
/* 공개 API                                                             */
/* ------------------------------------------------------------------ */

void Pwm_Init(const Pwm_ConfigType *ConfigPtr)
{
	Pwm_ChannelType ch;
	const Pwm_ChannelConfigType *cfg;
	uint32_t shift;
	uint32_t ccer;
	volatile uint32_t *ccmr;

	if (ConfigPtr == NULL)
	{
		return;
	}
	Pwm_CfgPtr = ConfigPtr;

	for (ch = 0u; ch < ConfigPtr->numChannels; ch++)
	{
		cfg = Pwm_GetChannel(ch);
		if (cfg == NULL)
		{
			continue;                                   /* 빈칸이거나 없는 채널 */
		}

		/* 1. 타이머 클럭 */
		Pwm_EnableTimerClock(cfg->timer);

		/* 2. 주기: 0이면 빼기에서 값이 넘어가므로 건너뜀 */
		if ((cfg->prescaler == 0u) || (cfg->period == 0u))
		{
			continue;
		}
		cfg->timer->CR1 &= ~(TIM_CR1_CEN | TIM_CR1_DIR | TIM_CR1_CMS);   /* 정지, 위로 세기, 에지 정렬 */
		cfg->timer->PSC  = (uint32_t)cfg->prescaler - 1u;
		cfg->timer->ARR  = (uint32_t)cfg->period - 1u;
		cfg->timer->CR1 |= TIM_CR1_ARPE;                                 /* ARR 버퍼 */

		/* 3. 출력 비교: PWM 모드 1 + CCR 프리로드, 출력 켜기와 극성 */
		ccmr  = Pwm_GetCcmr(cfg->timer, cfg->channel, &shift);
		*ccmr = (*ccmr & ~(0xFFuL << shift)) | ((PWM_OCM_PWM1 | TIM_CCMR1_OC1PE) << shift);

		*Pwm_GetCcr(cfg->timer, cfg->channel) = Pwm_DutyToCcr(cfg->period, cfg->defaultDuty);

		ccer = (uint32_t)(cfg->channel - 1u) * 4u;                       /* 0, 4, 8, 12 */
		cfg->timer->CCER &= ~(0xFuL << ccer);                            /* CCxE·CCxP·CCxNE·CCxNP 지움 */
		cfg->timer->CCER |= (TIM_CCER_CC1E << ccer)
		                  | ((cfg->polarity == PWM_LOW) ? (TIM_CCER_CC1P << ccer) : 0u);

		/* 4. 고급 타이머(TIM1)만: 출력 총 스위치 */
		if (IS_TIM_BREAK_INSTANCE(cfg->timer))
		{
			cfg->timer->BDTR |= TIM_BDTR_MOE;
		}

		/* 5. 버퍼 값 반영 → 카운터 시작 */
		cfg->timer->EGR  = TIM_EGR_UG;                                   /* PSC·ARR·CCR·RCR 반영, CNT = 0 */
		cfg->timer->CR1 |= TIM_CR1_CEN;
	}
}

void Pwm_SetDutyCycle(Pwm_ChannelType ChannelNumber, uint16_t DutyCycle)
{
	const Pwm_ChannelConfigType *cfg = Pwm_GetChannel(ChannelNumber);
	uint32_t shift;
	uint32_t mode;

	if (cfg == NULL)
	{
		return;
	}

	/* CCR 버퍼에 씀 → 현재 주기가 끝날 때 반영 */
	*Pwm_GetCcr(cfg->timer, cfg->channel) = Pwm_DutyToCcr(cfg->period, DutyCycle);

	/* Idle(강제 모드)이었다면 frozen을 거쳐 PWM으로.
	   강제 모드 → PWM으로 바로 바꾸면 OCREF가 갱신되지 않아, 100 %(CCR > ARR)에서는
	   비교 결과가 바뀌지 않아 출력이 Low에 갇힌다 (RM0008 TIMx_CCMR1 OC1M 주의) */
	mode = (*Pwm_GetCcmr(cfg->timer, cfg->channel, &shift) >> shift) & TIM_CCMR1_OC1M;
	if (mode != PWM_OCM_PWM1)
	{
		Pwm_SetOcMode(cfg, PWM_OCM_FROZEN);
		Pwm_SetOcMode(cfg, PWM_OCM_PWM1);
	}
}

void Pwm_SetOutputToIdle(Pwm_ChannelType ChannelNumber)
{
	const Pwm_ChannelConfigType *cfg = Pwm_GetChannel(ChannelNumber);

	if (cfg == NULL)
	{
		return;
	}

	/* Idle 레벨이 유효 레벨과 같으면 강제 활성, 다르면 강제 비활성 → OCxM은 버퍼가 없어 즉시 반영 */
	Pwm_SetOcMode(cfg, (cfg->idleState == cfg->polarity) ? PWM_OCM_FORCE_ACTIVE
	                                                     : PWM_OCM_FORCE_INACTIVE);
}

Pwm_OutputStateType Pwm_GetOutputState(Pwm_ChannelType ChannelNumber)
{
	const Pwm_ChannelConfigType *cfg = Pwm_GetChannel(ChannelNumber);
	uint32_t shift;
	uint32_t mode;
	uint32_t active;

	if (cfg == NULL)
	{
		return PWM_LOW;
	}

	mode = (*Pwm_GetCcmr(cfg->timer, cfg->channel, &shift) >> shift) & TIM_CCMR1_OC1M;

	if (mode == PWM_OCM_FORCE_ACTIVE)        { active = 1u; }
	else if (mode == PWM_OCM_FORCE_INACTIVE) { active = 0u; }
	else  /* PWM 모드 1: CNT < CCR 동안 유효 (PWM 중에는 읽는 순간마다 바뀜) */
	{
		active = (cfg->timer->CNT < *Pwm_GetCcr(cfg->timer, cfg->channel)) ? 1u : 0u;
	}

	/* 유효면 극성 레벨, 아니면 반대 레벨 */
	if (active != 0u)
	{
		return cfg->polarity;
	}
	return (cfg->polarity == PWM_HIGH) ? PWM_LOW : PWM_HIGH;
}
