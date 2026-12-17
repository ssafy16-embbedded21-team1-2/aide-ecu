#include "Can_Internal.h"

/* IDs that pass the hardware filter (CAN matrix). Anything else never reaches FIFO0. */
static const Can_IdType Can_RxIds[CAN_NUM_RX_IDS] =
{
    0x340u,     /* B_FAN_STATUS (board B -> board A, 100 ms) */
};

const Can_ConfigType Can_Config =
{
    /* 36 MHz / 4 / (1 + 15 + 2) = 500 kbit/s, sample point 88.9 %, SJW 1 -> BTR 0x001E0003 */
    .btr      = CAN_BTR_TIMING(4u, 15u, 2u, 1u),
    /* Automatic bus-off recovery. TXFP stays 0: the pending frame with the lowest ID goes first.
       NART stays 0: automatic retransmission on. */
    .mcr      = CAN_MCR_ABOM,
    .loopback = CAN_CFG_LOOPBACK,
    .rxIds    = Can_RxIds,
    .numRxIds = CAN_NUM_RX_IDS,
};
