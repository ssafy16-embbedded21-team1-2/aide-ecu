/*
 * Port.h
 *
 *  Created on: Dec 7, 2026
 *      Author: SSAFY
 */

#ifndef PORT_H_
#define PORT_H_

#include "Port_Cfg.h"
#include "Std_Types.h"

typedef struct
{
	uint8_t reserved;
}Port_ConfigType;

extern const Port_ConfigType Port_Config;

void Port_Init(const Port_ConfigType *ConfigPtr);


#endif /* PORT_H_ */
