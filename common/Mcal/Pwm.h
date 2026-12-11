/*
 * Pwm.h
 *
 *  Created on: Dec 11, 2026
 *      Author: SSAFY
 */

#ifndef PWM_H_
#define PWM_H_

#include "Std_Types.h"

typedef struct Pwm_ConfigType_s Pwm_ConfigType;   /* 이름만 공개, 내용은 Pwm_Internal.h */

#include "Pwm_Cfg.h"

extern const Pwm_ConfigType Pwm_Config;

void Pwm_Init(const Pwm_ConfigType *ConfigPtr);

#endif /* PWM_H_ */
