/*
 * Adc.h
 *
 *  Created on: Dec 18, 2026
 *      Author: SSAFY
 *
 *  Analog Digital Converter (AUTOSAR R4.0.3 Adc 중 한 번 변환·소프트웨어 시작만).
 *  ADC1 하나, 그룹 하나 = 채널 하나. 인터럽트·DMA 없이 폴링:
 *  Adc_StartGroupConversion → (다음 주기) Adc_GetGroupStatus == ADC_STREAM_COMPLETED → Adc_ReadGroup.
 */

#ifndef ADC_H_
#define ADC_H_

#include "Std_Types.h"

/* ---- AUTOSAR R4.0.3 Adc 타입 ---- */
typedef uint8_t  Adc_GroupType;          /* 그룹 번호 (설정 표의 인덱스) */
typedef uint16_t Adc_ValueGroupType;     /* 변환 결과 0~4095 (12비트, 오른쪽 정렬) */

typedef enum {
    ADC_IDLE = 0u,                       /* 시작 전, 또는 결과를 읽은 뒤 */
    ADC_BUSY,                            /* 변환 중 */
    ADC_STREAM_COMPLETED                 /* 변환 끝, 아직 안 읽음 */
} Adc_StatusType;

typedef struct Adc_ConfigType_s Adc_ConfigType;

#include "Adc_Cfg.h"

extern const Adc_ConfigType Adc_Config;

#define ADC_RESOLUTION_MAX   4095u       /* 12비트 최댓값 */

/* ---- API ---- */
void           Adc_Init(const Adc_ConfigType *ConfigPtr);    /* 클럭·보정. 보정 실패면 이후 Start가 거절됨 */
void           Adc_StartGroupConversion(Adc_GroupType Group);/* ADC가 다른 그룹을 변환 중이면 무시 */
Adc_StatusType Adc_GetGroupStatus(Adc_GroupType Group);
Std_ReturnType Adc_ReadGroup(Adc_GroupType Group, Adc_ValueGroupType *DataBufferPtr);   /* 끝난 결과가 없으면 E_NOT_OK */

#endif /* ADC_H_ */
