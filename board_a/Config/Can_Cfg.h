#ifndef CAN_CFG_H_
#define CAN_CFG_H_

/* Names needed to compile common/Mcal/Can.c. Board A does not call Can_Init yet (no Can_Cfg.c). */

/* Controller (F103RB has CAN1 only) */
#define CanConf_CanController_0        0u

/* Hardware objects: receive (HRH) first, then transmit (HTH) */
#define CanConf_CanHardwareObject_Rx   0u   /* FIFO0 */
#define CanConf_CanHardwareObject_Tx   1u   /* transmit mailboxes */

#endif /* CAN_CFG_H_ */
