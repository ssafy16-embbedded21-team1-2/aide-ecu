#include "Port_Internal.h"

/* CAN is not in board_a.ioc, so CubeMX shows PA11/PA12 as free pins. Do not reuse them there. */
static const Port_PinConfigType Port_PinCfg[PORT_NUM_PINS] =
{
    /* Pull-up: RX stays recessive (high) when no transceiver is connected */
    [PortConf_PortPin_CanRx] = { GPIOA, 11u, PORT_MODE_INPUT_PULLUP, PORT_SPEED_INPUT },
    [PortConf_PortPin_CanTx] = { GPIOA, 12u, PORT_MODE_AF_PP,        PORT_SPEED_50MHZ },
};

/*
 * Port_Init writes the whole AFIO_MAPR register, so every remap of this board must be listed here.
 * CAN needs no bit: CAN_REMAP = 00 is the default mapping PA11/PA12.
 */
const Port_ConfigType Port_Config =
{
    .pins      = Port_PinCfg,
    .numPins   = PORT_NUM_PINS,
    .afioRemap = AFIO_MAPR_I2C1_REMAP,          /* I2C1 -> PB8 (SCL) / PB9 (SDA) */
    .swjCfg    = AFIO_MAPR_SWJ_CFG_JTAGDISABLE, /* JTAG off, SWD on (same as HAL_MspInit) */
};
