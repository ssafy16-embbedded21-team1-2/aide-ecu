/*
 * IoHwAb_Fan.c
 */

#include "IoHwAb_Fan.h"
#include "Pwm.h"
#include "Icu.h"

#define IOHWAB_FAN_RPM_MAX            0xFFFFu
#define IOHWAB_FAN_TIMEOUT_CALLS      (IOHWAB_FAN_RPM_TIMEOUT_MS / IOHWAB_FAN_RPM_CALL_PERIOD_MS)

static uint16_t IoHwAb_FanRpm      = 0u;   /* 마지막으로 계산한 rpm */
static uint16_t IoHwAb_FanIdleCalls = 0u;  /* 새 주기 없이 지난 호출 수 */

void IoHwAb_FanInit(void)
{
    IoHwAb_FanRpm       = 0u;
    IoHwAb_FanIdleCalls = 0u;
    Icu_StartSignalMeasurement(IcuConf_IcuChannel_Hall);
}

void IoHwAb_FanSetDuty(uint8_t DutyPercent)
{
    uint32_t duty;

    if (DutyPercent > 100u)
    {
        DutyPercent = 100u;
    }
    duty = ((uint32_t)DutyPercent * PWM_DUTY_100_PERCENT) / 100u;   /* % → 0x0000~0x8000 */
    Pwm_SetDutyCycle(PwmConf_PwmChannel_Fan, (uint16_t)duty);
}

uint16_t IoHwAb_FanPeekRpm(void)
{
    return IoHwAb_FanRpm;
}

uint16_t IoHwAb_FanGetRpm(void)
{
    Icu_ValueType period;
    uint32_t      rpm;

    if (Icu_GetInputState(IcuConf_IcuChannel_Hall) == ICU_ACTIVE)
    {
        /* Icu 주기 = 한 바퀴 (자석 개수만큼 묶음) → rpm = 60 s / 한 바퀴 시간 */
        period = Icu_GetTimeElapsed(IcuConf_IcuChannel_Hall);
        if (period != 0u)
        {
            rpm = (60u * ICU_HALL_TICK_HZ) / period;
            IoHwAb_FanRpm = (rpm > IOHWAB_FAN_RPM_MAX) ? (uint16_t)IOHWAB_FAN_RPM_MAX : (uint16_t)rpm;
        }
        IoHwAb_FanIdleCalls = 0u;
    }
    else if (IoHwAb_FanIdleCalls < IOHWAB_FAN_TIMEOUT_CALLS)
    {
        IoHwAb_FanIdleCalls++;
        if (IoHwAb_FanIdleCalls >= IOHWAB_FAN_TIMEOUT_CALLS)
        {
            /* 멈춤: 0 rpm. 측정을 다시 시작해서 오래된 엣지 시각으로 재지 않게 함 */
            IoHwAb_FanRpm = 0u;
            Icu_StartSignalMeasurement(IcuConf_IcuChannel_Hall);
        }
    }
    else
    {
        /* 계속 멈춤: 0 유지 */
    }

    return IoHwAb_FanRpm;
}
