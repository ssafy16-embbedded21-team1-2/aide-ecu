/*
 * Port.c
 *
 *  Created on: Dec 7, 2026
 *      Author: SSAFY
 */


#include "Port.h"
#include "Port_Internal.h"

/* Port_PinModeType -> CNF bits (RM0008 Table 20) */
static const uint8_t Port_CnfTable[] =
{
    [PORT_MODE_INPUT_ANALOG]   = 0u,   /* 00 */
    [PORT_MODE_INPUT_FLOATING] = 1u,   /* 01 */
    [PORT_MODE_INPUT_PULLUP]   = 2u,   /* 10 + ODR=1 */
    [PORT_MODE_INPUT_PULLDOWN] = 2u,   /* 10 + ODR=0 */
    [PORT_MODE_OUTPUT_PP]      = 0u,   /* 00 */
    [PORT_MODE_OUTPUT_OD]      = 1u,   /* 01 */
    [PORT_MODE_AF_PP]          = 2u,   /* 10 */
    [PORT_MODE_AF_OD]          = 3u,   /* 11 */
};

void Port_Init(const Port_ConfigType *ConfigPtr)
{
    uint8_t i;
	if(ConfigPtr ==  NULL)
	{
		return;
	}

    /* 1. Clock: GPIOA..D and AFIO on APB2 (registers ignore writes while clock is off) */
    RCC->APB2ENR |= (RCC_APB2ENR_AFIOEN |
                     RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN |
                     RCC_APB2ENR_IOPCEN | RCC_APB2ENR_IOPDEN);
    (void)RCC->APB2ENR;   /* read back: wait until the enable takes effect */

    /* 2. AFIO remap: single write, because SWJ_CFG[26:24] is write-only.
       *    Every remap of the board must be in afioRemap (this overwrites MAPR). */
      AFIO->MAPR = ConfigPtr->afioRemap | ConfigPtr->swjCfg;

      for (i = 0u; i < ConfigPtr->numPins; i++)
          {
              const Port_PinConfigType *pinCfg = &ConfigPtr->pins[i];

              if ((pinCfg->port == NULL) || (pinCfg->pin > 15u))
              {
                  continue;   /* empty table slot or invalid pin: skip instead of HardFault */
              }

              volatile uint32_t *cr   = (pinCfg->pin < 8u) ? &pinCfg->port->CRL : &pinCfg->port->CRH;
              uint32_t           shift = ((uint32_t)pinCfg->pin % 8u) * 4u;
              uint32_t           bits  = ((uint32_t)Port_CnfTable[pinCfg->mode] << 2) | (uint32_t)pinCfg->speed;

              /* pull direction first (ODR), so the pin never floats the wrong way */
              if (pinCfg->mode == PORT_MODE_INPUT_PULLUP)
              {
                  pinCfg->port->BSRR = (1uL << pinCfg->pin);     /* ODR = 1 -> pull-up */
              }
              else if (pinCfg->mode == PORT_MODE_INPUT_PULLDOWN)
              {
                  pinCfg->port->BRR = (1uL << pinCfg->pin);      /* ODR = 0 -> pull-down */
              }
              else
              {
                  /* no pull: ODR unchanged */
              }

              *cr = (*cr & ~(0xFuL << shift)) | (bits << shift);
          }
}
