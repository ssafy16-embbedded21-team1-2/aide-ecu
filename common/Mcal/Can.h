/*
 * Can.h
 *
 *  Created on: Dec 9, 2026
 *      Author: SSAFY
 */

#ifndef CAN_H_
#define CAN_H_

#include "Std_Types.h"

typedef struct Can_ConfigType_s Can_ConfigType;

#include "Can_Cfg.h"

extern const Can_ConfigType Can_Config;

void Can_Init(const Can_ConfigType *Config);

#endif /* CAN_H_ */
