#ifndef DIO_CFG_H
#define DIO_CFG_H

#include "stm32f1xx.h"
#include "Dio.h"

typedef struct
{
	GPIO_TypeDef	*port;
	uint16_t		pinMask;
} Dio_ChannelCfgType;

#define DioConf_DioChannel_LD2	((Dio_ChannelType)0u)
#define DIO_NUM_CHANNELS		1u

extern const Dio_ChannelCfgType Dio_ChannelCfg[DIO_NUM_CHANNELS];

#endif
