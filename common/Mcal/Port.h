/*
 * Port.h
 *
 *  Created on: Dec 7, 2026
 *      Author: SSAFY
 */

#ifndef PORT_H_
#define PORT_H_

#include "Std_Types.h"


/* 핀 모드: 입력 4가지 + 출력 4가지 (F103 GPIO가 지원하는 전부) */
typedef enum
{
    PORT_MODE_INPUT_ANALOG = 0u,
    PORT_MODE_INPUT_FLOATING,
    PORT_MODE_INPUT_PULLUP,
    PORT_MODE_INPUT_PULLDOWN,
    PORT_MODE_OUTPUT_PP,        /* 범용 출력 푸시풀 */
    PORT_MODE_OUTPUT_OD,        /* 범용 출력 오픈 드레인 */
    PORT_MODE_AF_PP,            /* 대체 기능 푸시풀 (예: CAN_TX) */
    PORT_MODE_AF_OD             /* 대체 기능 오픈 드레인 (예: 팬 PWM PA8) */
} Port_PinModeType;

/* 출력 속도: 값이 그대로 CRL/CRH의 MODE 비트가 되게 맞춤 */
typedef enum
{
    PORT_SPEED_INPUT = 0u,      /* 입력 핀은 MODE = 00 */
    PORT_SPEED_10MHZ = 1u,      /* MODE = 01 */
    PORT_SPEED_2MHZ  = 2u,      /* MODE = 10 */
    PORT_SPEED_50MHZ = 3u       /* MODE = 11 */
} Port_PinSpeedType;


typedef uint8_t Port_PinType;   /* ① 추가 */
#include "Port_Cfg.h"


/* 내용은 Port_Internal.h에 있음 (위층에는 이름만 공개) */
typedef struct Port_ConfigType_s Port_ConfigType;

extern const Port_ConfigType Port_Config;   /* 보드별 Config/Port_Cfg.c */

void Port_Init(const Port_ConfigType *ConfigPtr);

#endif /* PORT_H_ */
