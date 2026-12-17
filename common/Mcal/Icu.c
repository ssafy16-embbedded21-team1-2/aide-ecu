/*
 * Icu.c
 *
 *  Created on: Dec 16, 2026
 *      Author: SSAFY
 *
 *  입력 캡처로 엣지 사이 시간을 잰다.
 *  타이머는 16비트라 넘침(update)을 세어 32비트 시각으로 늘린다 → 1 µs 틱이면 약 71분까지 이어서 잴 수 있음.
 */

#include <stddef.h>
#include "Icu_Internal.h"

#define ICU_HISTORY_SIZE   (ICU_MAX_EDGES_PER_PERIOD + 1u)   /* 엣지 시각 기록 칸 (2의 거듭제곱) */
#define ICU_HISTORY_MASK   (ICU_HISTORY_SIZE - 1u)
#define ICU_HALF_RANGE     (0x8000u)                         /* 16비트 카운터의 절반 */

#if ICU_NUM_CHANNELS > 0u
/* 채널마다 ISR과 태스크가 같이 쓰는 값 */
typedef struct {
    volatile uint32_t      overflow;                  /* 넘침 횟수 = 32비트 시각의 위 16비트 */
    volatile uint32_t      history[ICU_HISTORY_SIZE]; /* 최근 엣지 시각 */
    volatile uint8_t       head;                      /* 다음에 쓸 칸 */
    volatile uint8_t       edges;                     /* 시작 뒤 받은 엣지 수 (ICU_HISTORY_SIZE에서 멈춤) */
    volatile Icu_ValueType elapsed;                   /* 마지막 주기 [틱], 0 = 아직 없음 */
    volatile uint8_t       newValue;                  /* 1 = GetInputState가 아직 안 읽은 새 주기 */
    volatile uint8_t       running;
    volatile uint32_t      rejected;                  /* 너무 빨리 와서 버린 엣지 수 (누적) */
} Icu_ChannelStateType;

static Icu_ChannelStateType Icu_State[ICU_NUM_CHANNELS];
#endif

static const Icu_ConfigType *Icu_CfgPtr = NULL;

/* ------------------------------------------------------------------ */
/* 도우미 함수                                                          */
/* ------------------------------------------------------------------ */

/* 타이머마다 클럭 비트와 인터럽트 번호가 달라서 한곳에 모음. 모르는 타이머면 E_NOT_OK */
static Std_ReturnType Icu_EnableTimerClock(const TIM_TypeDef *tim, IRQn_Type *irq)
{
	volatile uint32_t dummy;

	if (tim == TIM2)      { RCC->APB1ENR |= RCC_APB1ENR_TIM2EN; *irq = TIM2_IRQn; }
	else if (tim == TIM3) { RCC->APB1ENR |= RCC_APB1ENR_TIM3EN; *irq = TIM3_IRQn; }
	else if (tim == TIM4) { RCC->APB1ENR |= RCC_APB1ENR_TIM4EN; *irq = TIM4_IRQn; }
	else                  { return E_NOT_OK; }

	dummy = RCC->APB1ENR;   /* 클럭이 반영될 때까지 한 번 읽음 */
	(void)dummy;
	return E_OK;
}

/* 채널 번호 검사를 한곳에서: Init 전, 범위 밖, 잘못된 설정이면 NULL */
static const Icu_ChannelConfigType *Icu_GetChannel(Icu_ChannelType Channel)
{
	const Icu_ChannelConfigType *cfg;

	if ((Icu_CfgPtr == NULL) || (Channel >= Icu_CfgPtr->numChannels) || (Channel >= ICU_NUM_CHANNELS))
	{
		return NULL;
	}
	cfg = &Icu_CfgPtr->channels[Channel];
	if ((cfg->timer == NULL) || (cfg->channel < 1u) || (cfg->channel > 4u))
	{
		return NULL;
	}
	return cfg;
}

/* CCR1~CCR4는 주소가 4바이트씩 이어져 있음 */
static volatile uint32_t *Icu_GetCcr(TIM_TypeDef *tim, uint8_t channel)
{
	return &tim->CCR1 + (channel - 1u);
}

/* 채널 n의 SR·DIER 비트 (CC1 = bit1, CC2 = bit2 …) */
static uint32_t Icu_CcFlag(uint8_t channel)
{
	return TIM_SR_CC1IF << (channel - 1u);
}

static uint32_t Icu_OverCaptureFlag(uint8_t channel)
{
	return TIM_SR_CC1OF << (channel - 1u);
}

/* ------------------------------------------------------------------ */
/* 공개 API                                                             */
/* ------------------------------------------------------------------ */

void Icu_Init(const Icu_ConfigType *ConfigPtr)
{
	Icu_ChannelType ch;
	const Icu_ChannelConfigType *cfg;
	IRQn_Type irq;
	uint32_t shift;
	uint32_t ccer;
	volatile uint32_t *ccmr;

	if (ConfigPtr == NULL)
	{
		return;
	}
	Icu_CfgPtr = ConfigPtr;

	for (ch = 0u; ch < ConfigPtr->numChannels; ch++)
	{
		cfg = Icu_GetChannel(ch);
		if ((cfg == NULL) || (cfg->prescaler == 0u) || (cfg->edge == ICU_BOTH_EDGES)
		    || (cfg->edgesPerPeriod == 0u) || (cfg->edgesPerPeriod > ICU_MAX_EDGES_PER_PERIOD))
		{
			continue;                                       /* 빈칸이거나 쓸 수 없는 설정 */
		}

		/* 1. 타이머 클럭 */
		if (Icu_EnableTimerClock(cfg->timer, &irq) != E_OK)
		{
			continue;
		}

		/* 2. 시간 기준: 16비트 전체를 돌며 넘침마다 update */
		cfg->timer->CR1 &= ~(TIM_CR1_CEN | TIM_CR1_DIR | TIM_CR1_CMS | TIM_CR1_CKD);
		cfg->timer->PSC  = (uint32_t)cfg->prescaler - 1u;
		cfg->timer->ARR  = 0xFFFFu;

		/* 3. 입력 캡처: CCxS = 01(TIx 입력), 분주 없음(모든 엣지), 필터 */
		shift = ((uint32_t)(cfg->channel - 1u) & 1u) * 8u;
		ccmr  = (cfg->channel <= 2u) ? &cfg->timer->CCMR1 : &cfg->timer->CCMR2;
		*ccmr = (*ccmr & ~(0xFFuL << shift))
		      | ((TIM_CCMR1_CC1S_0 | (((uint32_t)cfg->filter & 0xFu) << TIM_CCMR1_IC1F_Pos)) << shift);

		ccer = (uint32_t)(cfg->channel - 1u) * 4u;
		cfg->timer->CCER &= ~(0xFuL << ccer);
		cfg->timer->CCER |= (TIM_CCER_CC1E << ccer)
		                  | ((cfg->edge == ICU_FALLING_EDGE) ? (TIM_CCER_CC1P << ccer) : 0u);

		/* 4. 설정 반영 후 시작. UG가 UIF를 세우므로 깃발을 지움. 인터럽트는 Start에서 켬 */
		cfg->timer->DIER &= ~(TIM_DIER_UIE | (TIM_DIER_CC1IE << (cfg->channel - 1u)));
		cfg->timer->EGR   = TIM_EGR_UG;
		cfg->timer->SR    = 0u;
		cfg->timer->CR1  |= TIM_CR1_CEN;

		NVIC_SetPriority(irq, cfg->irqPriority);
		NVIC_EnableIRQ(irq);
	}
}

void Icu_StartSignalMeasurement(Icu_ChannelType Channel)
{
#if ICU_NUM_CHANNELS > 0u
	const Icu_ChannelConfigType *cfg = Icu_GetChannel(Channel);
	Icu_ChannelStateType *st;

	if (cfg == NULL)
	{
		return;
	}
	st = &Icu_State[Channel];

	/* 인터럽트를 끈 채로 기록을 지움 → 다시 켬 */
	cfg->timer->DIER &= ~(TIM_DIER_UIE | (TIM_DIER_CC1IE << (cfg->channel - 1u)));
	st->head     = 0u;
	st->edges    = 0u;
	st->elapsed  = 0u;
	st->newValue = 0u;
	st->running  = 1u;
	(void)*Icu_GetCcr(cfg->timer, cfg->channel);                     /* 남은 캡처 깃발 지움 */
	cfg->timer->SR    = ~(Icu_OverCaptureFlag(cfg->channel) | TIM_SR_UIF);
	cfg->timer->DIER |= TIM_DIER_UIE | (TIM_DIER_CC1IE << (cfg->channel - 1u));
#else
	(void)Channel;
#endif
}

void Icu_StopSignalMeasurement(Icu_ChannelType Channel)
{
#if ICU_NUM_CHANNELS > 0u
	const Icu_ChannelConfigType *cfg = Icu_GetChannel(Channel);

	if (cfg == NULL)
	{
		return;
	}
	cfg->timer->DIER &= ~(TIM_DIER_UIE | (TIM_DIER_CC1IE << (cfg->channel - 1u)));
	Icu_State[Channel].running = 0u;
#else
	(void)Channel;
#endif
}

Icu_ValueType Icu_GetTimeElapsed(Icu_ChannelType Channel)
{
#if ICU_NUM_CHANNELS > 0u
	if (Icu_GetChannel(Channel) == NULL)
	{
		return 0u;
	}
	return Icu_State[Channel].elapsed;      /* 32비트 읽기 한 번 = ISR과 섞이지 않음 */
#else
	(void)Channel;
	return 0u;
#endif
}

uint32_t Icu_GetRejectedEdges(Icu_ChannelType Channel)
{
#if ICU_NUM_CHANNELS > 0u
	if (Icu_GetChannel(Channel) == NULL)
	{
		return 0u;
	}
	return Icu_State[Channel].rejected;
#else
	(void)Channel;
	return 0u;
#endif
}

Icu_InputStateType Icu_GetInputState(Icu_ChannelType Channel)
{
#if ICU_NUM_CHANNELS > 0u
	if ((Icu_GetChannel(Channel) == NULL) || (Icu_State[Channel].newValue == 0u))
	{
		return ICU_IDLE;
	}
	Icu_State[Channel].newValue = 0u;
	return ICU_ACTIVE;
#else
	(void)Channel;
	return ICU_IDLE;
#endif
}

void Icu_Isr(Icu_ChannelType Channel)
{
#if ICU_NUM_CHANNELS > 0u
	const Icu_ChannelConfigType *cfg = Icu_GetChannel(Channel);
	Icu_ChannelStateType *st;
	uint32_t sr;
	uint32_t capture;
	uint32_t high;
	uint32_t now;
	uint8_t  back;

	if (cfg == NULL)
	{
		return;
	}
	st = &Icu_State[Channel];
	sr = cfg->timer->SR;

	if ((sr & Icu_CcFlag(cfg->channel)) != 0u)
	{
		capture = *Icu_GetCcr(cfg->timer, cfg->channel);             /* 읽으면 CCxIF가 지워짐 */
		high    = st->overflow;

		/* 넘침과 캡처가 같이 걸려 있고 캡처 값이 작으면: 넘친 뒤에 잡힌 엣지 → 위 16비트 +1 */
		if (((sr & TIM_SR_UIF) != 0u) && (capture < ICU_HALF_RANGE))
		{
			high++;
		}
		now = (high << 16) | capture;

		/* 직전 엣지에서 minEdgeTicks 안에 온 엣지 = 자석 한 번 지날 때 출력이 두 번 바뀐 것 → 버림 */
		if ((st->edges > 0u)
		    && ((now - st->history[(st->head - 1u) & ICU_HISTORY_MASK]) < cfg->minEdgeTicks))
		{
			st->rejected++;
		}
		else
		{
			st->history[st->head] = now;
			st->head = (uint8_t)((st->head + 1u) & ICU_HISTORY_MASK);
			if (st->edges < ICU_HISTORY_SIZE)
			{
				st->edges++;
			}

			/* edgesPerPeriod 엣지 전 시각과의 차이 = 한 주기 (자석 간격이 고르지 않아도 한 바퀴 단위로 맞음) */
			if (st->edges > cfg->edgesPerPeriod)
			{
				back = (uint8_t)((st->head - 1u - cfg->edgesPerPeriod) & ICU_HISTORY_MASK);
				st->elapsed  = now - st->history[back];                   /* 32비트 넘어가도 뺄셈은 맞음 */
				st->newValue = 1u;
			}
		}

		/* 읽기 전에 엣지가 또 와서 하나를 놓쳤으면 깃발만 지움 (다음 엣지부터 다시 맞음) */
		if ((sr & Icu_OverCaptureFlag(cfg->channel)) != 0u)
		{
			cfg->timer->SR = ~Icu_OverCaptureFlag(cfg->channel);
		}
	}

	if ((sr & TIM_SR_UIF) != 0u)
	{
		cfg->timer->SR = ~TIM_SR_UIF;
		st->overflow++;
	}
#else
	(void)Channel;
#endif
}
