/*
 * Port_Cfg.h
 *
 *  Created on: Dec 7, 2026
 *      Author: SSAFY
 */

#ifndef PORT_CFG_H_
#define PORT_CFG_H_

/* Port pin IDs: index of Port_PinCfg[], contiguous from 0 */
#define PortConf_PortPin_CanRx     ((Port_PinType)0u)   /* PB8 */
#define PortConf_PortPin_CanTx     ((Port_PinType)1u)   /* PB9 */
#define PortConf_PortPin_FanPwm    ((Port_PinType)2u)   /* PA8 */
#define PortConf_PortPin_Hall      ((Port_PinType)3u)   /* PB6 */
#define PortConf_PortPin_FanSupply ((Port_PinType)4u)   /* PA0 = A0, 팬 전원 분압 (ADC1_IN0) */
#define PORT_NUM_PINS              5u

#endif /* PORT_CFG_H_ */
