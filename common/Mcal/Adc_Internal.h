/*
 * Adc_Internal.h
 *
 *  Created on: Dec 18, 2026
 *      Author: SSAFY
 */

#ifndef ADC_INTERNAL_H_
#define ADC_INTERNAL_H_

#include "stm32f1xx.h"
#include "Adc.h"

/* 샘플링 시간 (ADC_SMPRx의 SMP 값 그대로). 입력 저항이 클수록 길게 */
typedef enum {
    ADC_SAMPLE_1_5   = 0u,
    ADC_SAMPLE_7_5,
    ADC_SAMPLE_13_5,
    ADC_SAMPLE_28_5,
    ADC_SAMPLE_41_5,
    ADC_SAMPLE_55_5,
    ADC_SAMPLE_71_5,
    ADC_SAMPLE_239_5                     /* 12 MHz에서 약 21 µs (변환 12.5 사이클 포함) */
} Adc_SampleTimeType;

/* 그룹 하나의 설정 */
typedef struct {
    uint8_t             channel;         /* ADC 입력 번호 0~17 (PA0 = 0) */
    Adc_SampleTimeType  sampleTime;
} Adc_GroupConfigType;

/* 전체 설정 */
struct Adc_ConfigType_s {
    const Adc_GroupConfigType *groups;   /* 그룹 표 주소 */
    uint8_t                    numGroups;
};

#endif /* ADC_INTERNAL_H_ */
