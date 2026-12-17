/*
 * Mcu.c
 *
 *  Created on: Dec 17, 2026
 *      Author: SSAFY
 */

#include "stm32f1xx.h"
#include "Mcu.h"

#define MCU_RESET_FLAGS_MASK  (RCC_CSR_LPWRRSTF | RCC_CSR_WWDGRSTF | RCC_CSR_IWDGRSTF | \
                               RCC_CSR_SFTRSTF  | RCC_CSR_PORRSTF  | RCC_CSR_PINRSTF)

static Mcu_RawResetType Mcu_ResetRaw  = 0u;
static uint8_t          Mcu_ResetRead = 0u;

Mcu_RawResetType Mcu_GetResetRawValue(void)
{
	if (Mcu_ResetRead == 0u)
	{
		/* 리셋 원인 플래그는 지우기 전까지 쌓이므로, 한 번 읽고 지워서 다음 리셋 원인만 남게 함 */
		Mcu_ResetRaw  = RCC->CSR & MCU_RESET_FLAGS_MASK;
		RCC->CSR     |= RCC_CSR_RMVF;
		Mcu_ResetRead = 1u;
	}
	return Mcu_ResetRaw;
}
