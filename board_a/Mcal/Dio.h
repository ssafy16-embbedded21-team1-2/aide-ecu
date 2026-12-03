#ifndef DIO_H
#define DIO_H

#include "Std_Types.h"
#include "Dio_Cfg.h"

typedef uint8_t Dio_ChannelType;
typedef uint8_t Dio_LevelType;

Dio_LevelType	Dio_ReadChannel(Dio_ChannelType ChannelId);
void			Dio_WriteChannel(Dio_ChannelType ChannelId, Dio_LevelType Level);
Dio_LevelType	Dio_FlipChannel(Dio_ChannelType ChannelId);

#endif
