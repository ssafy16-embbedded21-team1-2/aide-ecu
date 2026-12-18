/*
 * Port_Cfg.c
 *
 *  Created on: Dec 7, 2026
 *      Author: SSAFY
 */


#include "Port_Internal.h"

static const Port_PinConfigType Port_PinCfg[PORT_NUM_PINS] =
{
    [PortConf_PortPin_CanRx]  = { GPIOB, 8u, PORT_MODE_INPUT_PULLUP,   PORT_SPEED_INPUT },
    [PortConf_PortPin_CanTx]  = { GPIOB, 9u, PORT_MODE_AF_PP,          PORT_SPEED_50MHZ },
    [PortConf_PortPin_FanPwm] = { GPIOA, 8u, PORT_MODE_AF_OD,          PORT_SPEED_50MHZ },
    [PortConf_PortPin_Hall]   = { GPIOB, 6u, PORT_MODE_INPUT_FLOATING, PORT_SPEED_INPUT },
    [PortConf_PortPin_FanSupply] = { GPIOA, 0u, PORT_MODE_INPUT_ANALOG, PORT_SPEED_INPUT },   /* 5V 직접 연결 금지 (FT 핀 아님) */
};

const Port_ConfigType Port_Config =
{
    Port_PinCfg,                     /* pins      */
    PORT_NUM_PINS,                   /* numPins   */
    AFIO_MAPR_CAN_REMAP_REMAP2,      /* afioRemap : CAN -> PB8/PB9 */
    AFIO_MAPR_SWJ_CFG_JTAGDISABLE    /* swjCfg    : JTAG off, SWD on */
};
