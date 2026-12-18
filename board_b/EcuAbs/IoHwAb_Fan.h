/*
 * IoHwAb_Fan.h
 *
 *  I/O Hardware Abstraction (보드 B 냉각팬).
 *  SWC는 퍼센트·rpm 단위로만 말하고, PWM 채널·듀티 단위(0x8000)와 Icu 틱은 여기서 감춘다.
 */

#ifndef IOHWAB_FAN_H_
#define IOHWAB_FAN_H_

#include "Std_Types.h"

#define IOHWAB_FAN_RPM_CALL_PERIOD_MS   10u    /* IoHwAb_FanGetRpm을 부르는 주기 (FanCtrl = Task_10ms) */
#define IOHWAB_FAN_RPM_TIMEOUT_MS      500u    /* 이 시간 동안 새 주기가 없으면 0 rpm */

/* 팬 전원 전압 (PA0, 분압): mV = ADC × VREF / 4095 × (R1 + R2) / R2
 * 저항을 바꾸면 R1·R2만 고침. 멀티미터와 차이가 나면 VREF_MV로 맞춤 */
#define IOHWAB_FAN_VS_VREF_MV         3300u    /* ADC 기준 전압 (NUCLEO VDDA = 3.3 V) */
#define IOHWAB_FAN_VS_R1_OHM         10000u    /* 5V 쪽 저항 */
#define IOHWAB_FAN_VS_R2_OHM         10000u    /* GND 쪽 저항 */
#define IOHWAB_FAN_VS_AVG_SAMPLES        8u    /* 10 ms × 8 = 80 ms 평균 (PWM 흔들림 줄임, 2의 거듭제곱) */
#define IOHWAB_FAN_VS_INVALID       0xFFFFu    /* 값 없음·보정 실패·ADC 끝까지 참 (통합안 무효값) */

void     IoHwAb_FanInit(void);                     /* Icu_Init 다음에 한 번: rpm 측정 시작 */
void     IoHwAb_FanSetDuty(uint8_t DutyPercent);   /* 0~100 %, 넘으면 100으로 자름 */
uint16_t IoHwAb_FanGetRpm(void);                   /* 10 ms마다 호출, 멈춤이면 0 */
uint16_t IoHwAb_FanPeekRpm(void);                  /* 디버그용: 계산 없이 마지막 값만 */
uint16_t IoHwAb_FanGetSupplyMv(void);              /* 10 ms마다 호출: 지난 변환을 읽고 다음 변환 시작, 평균 mV */
uint16_t IoHwAb_FanPeekSupplyMv(void);             /* 디버그용: 마지막 값만 */

#endif /* IOHWAB_FAN_H_ */
