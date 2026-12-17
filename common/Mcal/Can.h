/*
 * Can.h
 *
 *  Created on: Dec 9, 2026
 *      Author: SSAFY
 */

#ifndef CAN_H_
#define CAN_H_

#include "ComStack_Types.h"
#include "Can_GeneralTypes.h"

typedef struct Can_ConfigType_s Can_ConfigType;

#include "Can_Cfg.h"

extern const Can_ConfigType Can_Config;

void           Can_Init(const Can_ConfigType *Config);
Can_ReturnType Can_SetControllerMode(uint8_t Controller, Can_StateTransitionType Transition);
Can_ReturnType Can_Write(Can_HwHandleType Hth, const Can_PduType *PduInfo);
void           Can_MainFunction_Write(void);
void           Can_MainFunction_Read(void);
void           Can_MainFunction_BusOff(void);

/* ---- 프로젝트 확장 (AUTOSAR R4.0.3에는 없음) ---- */
typedef enum {
    CAN_ERRSTATE_ACTIVE = 0u,
    CAN_ERRSTATE_WARNING,
    CAN_ERRSTATE_PASSIVE,
    CAN_ERRSTATE_BUSOFF
} Can_ErrorStateType;

typedef struct {
    uint8_t            tec;             /* 송신 에러 카운터 */
    uint8_t            rec;             /* 수신 에러 카운터 */
    Can_ErrorStateType state;           /* 현재 에러 상태 */
    uint8_t            lastErrorCode;   /* 마지막 LEC (0 = 아직 없음) */
    uint16_t           busOffCount;     /* 버스오프 누적 횟수 */
    uint16_t           rxOverrunCount;  /* FIFO 오버런 누적 횟수 */
} Can_ErrorStatusType;

Std_ReturnType Can_GetErrorStatus(uint8_t Controller, Can_ErrorStatusType *Status);

#endif /* CAN_H_ */
