#include "Os.h"
#include "Dio.h"
#include "Can.h"
#include "Com.h"
#include "Cdd_Bmp280.h"
#include "Cdd_FaultInj.h"
#include "Cdd_DbgShell.h"
#include "Rte_TempSensor.h"
#include "Rte_ThermalCtrl.h"
#include "Rte_FanMonitor.h"
#include "Rte_CanMonitor.h"

#define TASK10MS_LED_TOGGLE_COUNT	(50U)


TASK(Task_10ms)
{
	static uint8_t Task10ms_Count = 0;

    Can_MainFunction_Read();        /* receive: Can -> CanIf -> PduR -> Com */
    FanMonitor_Run10ms();           /* right after: sees every B_FAN_STATUS frame, 10 ms timeout resolution */
    Can_MainFunction_Write();       /* confirmation of the frames sent by Task_100ms */
    Can_MainFunction_BusOff();      /* bus-off and error counters */
    CanMonitor_Run10ms();           /* right after: sees this period's bus-off count and confirmed frames */
    Cdd_DbgShell_MainFunction();    /* UART shell: echo within 10 ms, output limited per call */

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
    Cdd_FaultInj_MainFunction();    /* first: a start, stop or timeout applies to this whole period */
    TempSensor_Run100ms();          /* uses the value read at the end of the last period */
    ThermalCtrl_Run100ms();         /* after TempSensor: uses the temperature of this period */
    Com_MainFunctionTx();           /* A_FAN_CMD, A_THERMAL_STATUS with the values of this period */
    Cdd_Bmp280_MainFunction();      /* I2C last: its varying time must not delay the CAN transmission */
    (void)TerminateTask();
}
