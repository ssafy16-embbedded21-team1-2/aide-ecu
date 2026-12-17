#ifndef PORT_CFG_H_
#define PORT_CFG_H_

/*
 * Port pin IDs: index of Port_PinCfg[] in Port_Cfg.c, contiguous from 0.
 * Only pins that CubeMX does not set up are listed. LD2, B1, USART2 and I2C1
 * are still configured by MX_GPIO_Init and the HAL MSP functions.
 */
#define PortConf_PortPin_CanRx     ((Port_PinType)0u)   /* PA11 */
#define PortConf_PortPin_CanTx     ((Port_PinType)1u)   /* PA12 */
#define PORT_NUM_PINS              2u

#endif /* PORT_CFG_H_ */
