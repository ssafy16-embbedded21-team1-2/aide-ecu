/*
 * Port_Internal.h
 *
 *  Created on: Dec 7, 2026
 *      Author: SSAFY
 */

#ifndef PORT_INTERNAL_H_
#define PORT_INTERNAL_H_

#include "stm32f1xx.h"
#include "Port.h"

/* 핀 하나의 설정 */
typedef struct
{
    GPIO_TypeDef      *port;    /* GPIOA, GPIOB, ... */
    uint8_t            pin;     /* 0 ~ 15 */
    Port_PinModeType   mode;
    Port_PinSpeedType  speed;   /* 입력이면 PORT_SPEED_INPUT */
} Port_PinConfigType;

/* Port 전체 설정 (Port.h에서 이름만 선언한 구조체의 실제 내용) */
struct Port_ConfigType_s
{
    const Port_PinConfigType *pins;     /* 핀 설정 표 */
    uint8_t                   numPins;  /* 표의 핀 개수 */
    uint32_t                  afioRemap;/* AFIO_MAPR 리맵 비트 (SWJ 제외) */
    uint32_t                  swjCfg;   /* AFIO_MAPR SWJ_CFG 비트 */
};

#endif /* PORT_INTERNAL_H_ */
