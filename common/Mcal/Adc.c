/*
 * Adc.c
 *
 *  Created on: Dec 18, 2026
 *      Author: SSAFY
 *
 *  ADC1을 레지스터로 직접 다룬다 (HAL ADC 모듈은 꺼져 있음).
 *  ADC 클럭 = PCLK2 72 MHz / 6 = 12 MHz (F103 상한 14 MHz).
 */

#include <stddef.h>
#include "Adc_Internal.h"

#define ADC_CAL_TIMEOUT      100000u     /* 보정 대기 루프 상한 (실제로는 약 7 µs면 끝남) */
#define ADC_STAB_LOOPS       100u        /* ADON 뒤 안정화 대기 (tSTAB 1 µs 이상) */

#if ADC_NUM_GROUPS > 0u
static const Adc_ConfigType *Adc_CfgPtr = NULL;
static uint8_t        Adc_Ready = 0u;               /* 1 = 보정까지 끝남 */
static Adc_GroupType  Adc_ActiveGroup;              /* 마지막으로 시작한 그룹 */
static Adc_StatusType Adc_Status[ADC_NUM_GROUPS];
#endif

/* ------------------------------------------------------------------ */
/* 도우미 함수                                                          */
/* ------------------------------------------------------------------ */

#if ADC_NUM_GROUPS > 0u
/* 그룹 번호 검사를 한곳에서: Init 전, 보정 실패, 범위 밖이면 NULL */
static const Adc_GroupConfigType *Adc_GetGroup(Adc_GroupType Group)
{
	if ((Adc_CfgPtr == NULL) || (Adc_Ready == 0u) ||
	    (Group >= Adc_CfgPtr->numGroups) || (Group >= ADC_NUM_GROUPS))
	{
		return NULL;
	}
	return &Adc_CfgPtr->groups[Group];
}

/* 채널마다 샘플링 시간 칸: 0~9는 SMPR2, 10~17은 SMPR1 (칸마다 3비트) */
static void Adc_SetSampleTime(uint8_t ch, Adc_SampleTimeType smp)
{
	if (ch < 10u)
	{
		ADC1->SMPR2 = (ADC1->SMPR2 & ~(7u << (3u * ch))) | ((uint32_t)smp << (3u * ch));
	}
	else
	{
		ch = (uint8_t)(ch - 10u);
		ADC1->SMPR1 = (ADC1->SMPR1 & ~(7u << (3u * ch))) | ((uint32_t)smp << (3u * ch));
	}
}
#endif

/* ------------------------------------------------------------------ */
/* API                                                                  */
/* ------------------------------------------------------------------ */

void Adc_Init(const Adc_ConfigType *ConfigPtr)
{
#if ADC_NUM_GROUPS > 0u
	volatile uint32_t wait;
	uint8_t g;

	Adc_CfgPtr = ConfigPtr;
	Adc_Ready  = 0u;
	if ((ConfigPtr == NULL) || (ConfigPtr->numGroups == 0u))
	{
		return;
	}

	/* 클럭: ADC 12 MHz, ADC1 켬 */
	RCC->CFGR    = (RCC->CFGR & ~RCC_CFGR_ADCPRE) | RCC_CFGR_ADCPRE_DIV6;
	RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;
	wait = RCC->APB2ENR;   /* 클럭이 반영될 때까지 한 번 읽음 */

	/* 한 번 변환, 소프트웨어 시작, 오른쪽 정렬, 채널 1개 */
	ADC1->CR1 = 0u;
	ADC1->CR2 = ADC_CR2_EXTSEL | ADC_CR2_EXTTRIG;   /* EXTSEL = 111 (SWSTART) */
	ADC1->SQR1 = 0u;                                 /* L = 0 → 변환 1개 */

	for (g = 0u; g < ConfigPtr->numGroups; g++)
	{
		Adc_SetSampleTime(ConfigPtr->groups[g].channel, ConfigPtr->groups[g].sampleTime);
		Adc_Status[g] = ADC_IDLE;
	}

	/* 켜고 안정화 기다린 뒤 보정 (RM0008 11.4: 보정은 ADON 뒤 2 사이클 이상 지나서) */
	ADC1->CR2 |= ADC_CR2_ADON;
	for (wait = 0u; wait < ADC_STAB_LOOPS; wait++) { }

	ADC1->CR2 |= ADC_CR2_RSTCAL;
	for (wait = 0u; ((ADC1->CR2 & ADC_CR2_RSTCAL) != 0u) && (wait < ADC_CAL_TIMEOUT); wait++) { }
	ADC1->CR2 |= ADC_CR2_CAL;
	for (wait = 0u; ((ADC1->CR2 & ADC_CR2_CAL) != 0u) && (wait < ADC_CAL_TIMEOUT); wait++) { }

	if ((ADC1->CR2 & (ADC_CR2_RSTCAL | ADC_CR2_CAL)) == 0u)
	{
		Adc_Ready = 1u;   /* 보정이 안 끝나면 Ready = 0 → 위층은 값을 무효로 봄 */
	}
#else
	(void)ConfigPtr;      /* 보드 A: ADC 안 씀 */
#endif
}

void Adc_StartGroupConversion(Adc_GroupType Group)
{
#if ADC_NUM_GROUPS > 0u
	const Adc_GroupConfigType *cfg = Adc_GetGroup(Group);
	Adc_GroupType g;

	if (cfg == NULL)
	{
		return;
	}
	for (g = 0u; g < ADC_NUM_GROUPS; g++)
	{
		if (Adc_Status[g] == ADC_BUSY)
		{
			return;      /* ADC 하나라 변환 중이면 시작 안 함 */
		}
	}

	Adc_Status[Group] = ADC_BUSY;
	Adc_ActiveGroup   = Group;
	ADC1->SQR3 = cfg->channel;                       /* 첫 번째(유일한) 변환 = 이 채널 */
	ADC1->SR   = ~(uint32_t)ADC_SR_EOC;                       /* EOC 지움 (rc_w0) */
	ADC1->CR2 |= ADC_CR2_SWSTART;
#else
	(void)Group;
#endif
}

Adc_StatusType Adc_GetGroupStatus(Adc_GroupType Group)
{
#if ADC_NUM_GROUPS > 0u
	if (Adc_GetGroup(Group) == NULL)
	{
		return ADC_IDLE;
	}
	if ((Adc_Status[Group] == ADC_BUSY) && (Adc_ActiveGroup == Group) &&
	    ((ADC1->SR & ADC_SR_EOC) != 0u))
	{
		Adc_Status[Group] = ADC_STREAM_COMPLETED;
	}
	return Adc_Status[Group];
#else
	(void)Group;
	return ADC_IDLE;
#endif
}

Std_ReturnType Adc_ReadGroup(Adc_GroupType Group, Adc_ValueGroupType *DataBufferPtr)
{
#if ADC_NUM_GROUPS > 0u
	if ((DataBufferPtr == NULL) || (Adc_GetGroupStatus(Group) != ADC_STREAM_COMPLETED))
	{
		return E_NOT_OK;
	}
	*DataBufferPtr    = (Adc_ValueGroupType)(ADC1->DR & 0x0FFFu);   /* DR을 읽으면 EOC도 지워짐 */
	Adc_Status[Group] = ADC_IDLE;
	return E_OK;
#else
	(void)Group;
	(void)DataBufferPtr;
	return E_NOT_OK;
#endif
}
