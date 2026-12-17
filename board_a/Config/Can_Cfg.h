#ifndef CAN_CFG_H_
#define CAN_CFG_H_

/* Controller (F103RB has CAN1 only) */
#define CanConf_CanController_0        0u

/* Hardware objects: receive (HRH) first, then transmit (HTH) */
#define CanConf_CanHardwareObject_Rx   0u   /* FIFO0 */
#define CanConf_CanHardwareObject_Tx   1u   /* transmit mailboxes */

#define CAN_NUM_RX_IDS                 1u   /* entries in Can_RxIds[], Can_Cfg.c */

/* 1 = internal loopback for bench tests. PA12 still drives the frames out,
   so disconnect the transceiver first. Commit only with 0. */
#define CAN_CFG_LOOPBACK               0u

#endif /* CAN_CFG_H_ */
