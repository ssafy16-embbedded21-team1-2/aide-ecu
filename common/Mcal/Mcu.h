/*
 * Mcu.h
 *
 *  Created on: Dec 17, 2026
 *      Author: SSAFY
 *
 *  Microcontroller Unit driver (AUTOSAR R4.0.3 Mcu 중 리셋 원인 읽기만).
 *  설정 표가 없어서 보드마다 Mcu_Cfg가 필요 없다.
 */

#ifndef MCU_H_
#define MCU_H_

#include "Std_Types.h"

typedef uint32_t Mcu_RawResetType;

/* RCC_CSR의 리셋 원인 비트 (첫 호출 때 읽고 레지스터는 지움, 이후에는 같은 값) */
Mcu_RawResetType Mcu_GetResetRawValue(void);

#endif /* MCU_H_ */
