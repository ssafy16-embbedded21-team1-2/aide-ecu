#include "Os.h"
#include "Dio.h"
#include "Cdd_Bmp280.h"

#define TASK10MS_LED_TOGGLE_COUNT	(50U)


TASK(Task_10ms)
{
	static uint8_t Task10ms_Count = 0;

	Task10ms_Count++;
	if (Task10ms_Count == TASK10MS_LED_TOGGLE_COUNT)
	{
		Dio_FlipChannel(DioConf_DioChannel_LD2);
		Task10ms_Count = 0U;
	}
    (void)TerminateTask();
}

TASK(Task_100ms)
{
	Cdd_Bmp280_MainFunction();
    (void)TerminateTask();
}
