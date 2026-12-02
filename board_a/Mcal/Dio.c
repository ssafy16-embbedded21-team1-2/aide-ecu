#include "Dio.h"
#include "Dio_Cfg.h"

#define DIO_BSRR_RESET_SHIFT 16u

Dio_LevelType Dio_ReadChannel(Dio_ChannelType ChannelId)
{
	if (ChannelId >= DIO_NUM_CHANNELS)
	{
		return STD_LOW;
	}
	const Dio_ChannelCfgType *ch = &Dio_ChannelCfg[ChannelId];
	return ((ch->port->IDR & ch->pinMask) != 0u) ? STD_HIGH : STD_LOW;
}

void Dio_WriteChannel(Dio_ChannelType ChannelId, Dio_LevelType Level)
{
	if (ChannelId >= DIO_NUM_CHANNELS)
	{
		return;
	}
	const Dio_ChannelCfgType *ch = &Dio_ChannelCfg[ChannelId];
	ch->port->BSRR	= (Level == STD_HIGH)
					? (uint32_t)ch->pinMask
					: ((uint32_t)ch->pinMask << DIO_BSRR_RESET_SHIFT);
}

Dio_LevelType Dio_FlipChannel(Dio_ChannelType ChannelId)
{
	if (ChannelId >= DIO_NUM_CHANNELS)
	{
		return STD_LOW;
	}
	const Dio_ChannelCfgType *ch = &Dio_ChannelCfg[ChannelId];
	Dio_LevelType next = ((ch->port->ODR & ch->pinMask) != 0u) ? STD_LOW :STD_HIGH;
	Dio_WriteChannel(ChannelId, next);
	return next;
}
