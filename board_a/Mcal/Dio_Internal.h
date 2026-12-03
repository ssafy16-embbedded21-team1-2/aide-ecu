#ifndef DIO_INTERNAL_H
#define DIO_INTERNAL_H

#include "stm32f1xx.h"
#include "Dio.h"

typedef struct
{
    GPIO_TypeDef *port;
    uint16_t      pinMask;
} Dio_ChannelCfgType;

extern const Dio_ChannelCfgType Dio_ChannelCfg[DIO_NUM_CHANNELS];

#endif
