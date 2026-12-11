/*
 * Pwm.c
 *
 *  Created on: Dec 11, 2026
 *      Author: SSAFY
 */

#include <stddef.h>
#include "Pwm_Internal.h"

#define PWM_DUTY_SHIFT   15u      /* 0x8000 = 2^15 = 100 % */

static const Pwm_ConfigType *Pwm_CfgPtr = NULL; /* Init 이후 다른 API가 설정 표를 찾을 때 사용 */

/* 타이머마다 클럭 비트와 버스가 달라서 한곳에 모음 */
static void Pwm_EnableTimerClock(const TIM_TypeDef *tim) {
	volatile uint32_t dummy;

	if (tim == TIM1) {
		RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;
		dummy = RCC->APB2ENR;
	} else if (tim == TIM2) {
		RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
		dummy = RCC->APB1ENR;
	} else if (tim == TIM3) {
		RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;
		dummy = RCC->APB1ENR;
	} else if (tim == TIM4) {
		RCC->APB1ENR |= RCC_APB1ENR_TIM4EN;
		dummy = RCC->APB1ENR;
	} else {
		return;
	}

	(void) dummy; /* 클럭이 반영될 때까지 한 번 읽음 */
}

/* CCR1~CCR4는 주소가 4바이트씩 이어져 있음 (RM0008 TIM1 레지스터 맵) */
static volatile uint32_t* Pwm_GetCcr(TIM_TypeDef *tim, uint8_t channel) {
	return &tim->CCR1 + (channel - 1u);
}

/* 듀티(0x0000~0x8000) → CCR. 100 %면 CCR = period(= ARR + 1) → 계속 High */
static uint32_t Pwm_DutyToCcr(Pwm_PeriodType period, uint16_t duty) {
	if (duty > PWM_DUTY_100_PERCENT) {
		duty = PWM_DUTY_100_PERCENT;
	}
	return ((uint32_t) period * duty) >> PWM_DUTY_SHIFT;
}

void Pwm_Init(const Pwm_ConfigType *ConfigPtr) {
	uint8_t ch;
	const Pwm_ChannelConfigType *cfg;

	if (ConfigPtr == NULL) {
		return;
	}
	Pwm_CfgPtr = ConfigPtr;

	for (ch = 0u; ch < ConfigPtr->numChannels; ch++) {
		cfg = &ConfigPtr->channels[ch];
		if ((cfg->timer == NULL) || (cfg->channel < 1u)
				|| (cfg->channel > 4u)) {
			continue; /* 빈칸이거나 없는 채널 */
		}

		/* 4-1. 타이머 클럭 */
		Pwm_EnableTimerClock(cfg->timer);

		/* 4-2. 주기: 0이면 빼기에서 값이 넘어가므로 건너뜀 */
		if ((cfg->prescaler == 0u) || (cfg->period == 0u)) {
			continue;
		}

		cfg->timer->CR1 &= ~(TIM_CR1_CEN | TIM_CR1_DIR | TIM_CR1_CMS); /* 정지, 위로 세기, 에지 정렬 */
		cfg->timer->PSC = (uint32_t) cfg->prescaler - 1u; /* 0 */
		cfg->timer->ARR = (uint32_t) cfg->period - 1u; /* 3599 */
		cfg->timer->CR1 |= TIM_CR1_ARPE;

		/* 4-3. 출력 비교: PWM 모드 1 + CCR 프리로드 */
		{
			uint32_t shift = ((uint32_t) (cfg->channel - 1u) & 1u) * 8u; /* 채널 1·3 = 0, 2·4 = 8 */
			volatile uint32_t *ccmr =
					(cfg->channel <= 2u) ?
							&cfg->timer->CCMR1 : &cfg->timer->CCMR2;
			uint32_t ccer = (uint32_t) (cfg->channel - 1u) * 4u; /* 0, 4, 8, 12 */

			*ccmr = (*ccmr & ~(0xFFuL << shift))
					| ((TIM_CCMR1_OC1M_2 | TIM_CCMR1_OC1M_1 | TIM_CCMR1_OC1PE)
							<< shift);

			*Pwm_GetCcr(cfg->timer, cfg->channel) = Pwm_DutyToCcr(cfg->period,
					cfg->defaultDuty);

			cfg->timer->CCER &= ~(0xFuL << ccer); /* CCxE·CCxP·CCxNE·CCxNP 지움 */
			cfg->timer->CCER |=
					(TIM_CCER_CC1E << ccer)
							| ((cfg->polarity == PWM_LOW) ?
									(TIM_CCER_CC1P << ccer) : 0u);
		}

		/* 4-4. 고급 타이머(TIM1)만: 출력 총 스위치 */
		if (IS_TIM_BREAK_INSTANCE(cfg->timer))
		{
			cfg->timer->BDTR |= TIM_BDTR_MOE;
		}

		/* 4-5. 버퍼 값 반영 → 카운터 시작 */
				cfg->timer->EGR  = TIM_EGR_UG;     /* 업데이트 이벤트: PSC·ARR·CCR·RCR 반영, CNT = 0 */
				cfg->timer->CR1 |= TIM_CR1_CEN;    /* 카운터 시작 */
	}
}

void Pwm_SetDutyCycle(Pwm_ChannelType ChannelNumber, uint16_t DutyCycle)
{
	const Pwm_ChannelConfigType *cfg;

	/* Init 전이거나 없는 채널이면 아무것도 안 함 */
	if ((Pwm_CfgPtr == NULL) || (ChannelNumber >= Pwm_CfgPtr->numChannels))
	{
		return;
	}

	cfg = &Pwm_CfgPtr->channels[ChannelNumber];
	if ((cfg->timer == NULL) || (cfg->channel < 1u) || (cfg->channel > 4u))
	{
		return;
	}

	/* CCR 버퍼(OC1PE)에 씀 → 지금 주기가 끝날 때 반영 */
	*Pwm_GetCcr(cfg->timer, cfg->channel) = Pwm_DutyToCcr(cfg->period, DutyCycle);
}
