#include "Dio.h"
#include "Dio_Internal.h"

#define DIO_BSRR_RESET_SHIFT 16u

static void Dio_SetLevel(const Dio_ChannelCfgType *ch, Dio_LevelType Level)
{
	ch->port->BSRR 	= (Level == STD_HIGH)
					? (uint32_t)ch->pinMask
					: ((uint32_t)ch->pinMask << DIO_BSRR_RESET_SHIFT);
}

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
	Dio_SetLevel(&Dio_ChannelCfg[ChannelId], Level);
}

Dio_LevelType Dio_FlipChannel(Dio_ChannelType ChannelId)
{
	if (ChannelId >= DIO_NUM_CHANNELS)
	{
		return STD_LOW;
	}
	const Dio_ChannelCfgType *ch = &Dio_ChannelCfg[ChannelId];

	uint32_t primask = __get_PRIMASK();
	__disable_irq();

	Dio_LevelType next = ((ch->port->IDR & ch->pinMask) != 0u) ? STD_LOW :STD_HIGH;
	Dio_SetLevel(ch, next);

	__set_PRIMASK(primask);
	return next;
}
