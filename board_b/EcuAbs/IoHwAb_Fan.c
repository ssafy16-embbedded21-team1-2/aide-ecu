/*
 * IoHwAb_Fan.c
 */

#include "IoHwAb_Fan.h"
#include "Pwm.h"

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

uint16_t IoHwAb_FanGetRpm(void)
{
    return 0u;   /* TODO(PJT-31): Icu 입력 캡처로 측정 */
}
