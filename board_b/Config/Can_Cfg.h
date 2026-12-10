/*
 * Can_Cfg.h
 *
 *  Created on: Dec 9, 2026
 *      Author: SSAFY
 */

#ifndef CAN_CFG_H_
#define CAN_CFG_H_

/* 컨트롤러 (F103RB는 CAN1 하나) */
#define CanConf_CanController_0        0u

/* 하드웨어 객체: 받는 쪽(HRH)이 먼저, 보내는 쪽(HTH)이 뒤 */
#define CanConf_CanHardwareObject_Rx   0u   /* FIFO0 */
#define CanConf_CanHardwareObject_Tx   1u   /* 송신 메일박스 */

#define CAN_NUM_RX_IDS                 2u

#endif /* CAN_CFG_H_ */
