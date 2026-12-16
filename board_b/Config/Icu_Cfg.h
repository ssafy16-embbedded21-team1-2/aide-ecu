/*
 * Icu_Cfg.h
 *
 *  Created on: Dec 16, 2026
 *      Author: SSAFY
 */

#ifndef ICU_CFG_H_
#define ICU_CFG_H_

/* 채널 이름표 (설정 표의 인덱스) */
#define IcuConf_IcuChannel_Hall   ((Icu_ChannelType)0u)   /* PB6 = 아두이노 D10, TIM4_CH1 ← A3144E 홀 센서 */

#define ICU_NUM_CHANNELS          1u

/* 홀 채널 값 (IoHwAb가 rpm 계산에 씀) */
#define ICU_HALL_TICK_HZ          1000000u   /* 1 틱 = 1 µs (72 MHz / 72) */
#define ICU_HALL_PULSES_PER_REV   1u         /* 자석 개수. 바꾸면 이 숫자만 고침 (최대 7) */
#define ICU_HALL_MIN_EDGE_US      (5000u / ICU_HALL_PULSES_PER_REV)   /* 엣지 사이 최소 간격: 1개면 5 ms = 12000 rpm 이상은 잡음 */

#endif /* ICU_CFG_H_ */
