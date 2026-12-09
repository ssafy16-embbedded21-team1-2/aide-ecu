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

#endif /* CAN_H_ */
