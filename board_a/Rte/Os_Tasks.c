#include "Os.h"
#include "Dio.h"
#include "Cdd_Bmp280.h"
#include "Rte_TempSensor.h"
#include "Rte_ThermalCtrl.h"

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
    TempSensor_Run100ms();          /* uses the value read at the end of the last period */
    ThermalCtrl_Run100ms();         /* after TempSensor: uses the temperature of this period */
    /* Com transmission and FanMonitor go here */
    Cdd_Bmp280_MainFunction();      /* I2C last: its varying time must not delay the CAN transmission */
    (void)TerminateTask();
}
