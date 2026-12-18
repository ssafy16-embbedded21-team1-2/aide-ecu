/*
 * Adc_Cfg.c
 *
 *  Created on: Dec 18, 2026
 *      Author: SSAFY
 */

#include "Adc_Internal.h"

/* 그룹 표: 인덱스 = Adc_Cfg.h의 이름표 */
static const Adc_GroupConfigType Adc_GroupCfg[ADC_NUM_GROUPS] = {
    [AdcConf_AdcGroup_FanSupply] = {
        .channel    = 0u,                  /* ADC1_IN0 = PA0 */
        .sampleTime = ADC_SAMPLE_239_5,    /* 분압 저항(10k‖10k = 5 kΩ)에도 충분히 길게 */
    },
};

const Adc_ConfigType Adc_Config = {
    .groups    = Adc_GroupCfg,
    .numGroups = ADC_NUM_GROUPS,
};
