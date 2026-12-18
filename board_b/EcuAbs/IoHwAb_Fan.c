/*
 * IoHwAb_Fan.c
 */

#include "IoHwAb_Fan.h"
#include "Pwm.h"
#include "Icu.h"
#include "Adc.h"

#define IOHWAB_FAN_RPM_MAX            0xFFFFu
#define IOHWAB_FAN_TIMEOUT_CALLS      (IOHWAB_FAN_RPM_TIMEOUT_MS / IOHWAB_FAN_RPM_CALL_PERIOD_MS)

static uint16_t IoHwAb_FanRpm      = 0u;   /* 마지막으로 계산한 rpm */
static uint16_t IoHwAb_FanIdleCalls = 0u;  /* 새 주기 없이 지난 호출 수 */

/* 팬 전원 전압: 최근 원시값 기록 (평균용) */
static uint16_t IoHwAb_VsRaw[IOHWAB_FAN_VS_AVG_SAMPLES];
static uint8_t  IoHwAb_VsHead  = 0u;
static uint8_t  IoHwAb_VsCount = 0u;                     /* 모은 개수 (AVG_SAMPLES에서 멈춤) */
static uint16_t IoHwAb_VsMv    = IOHWAB_FAN_VS_INVALID;  /* 마지막 결과 */

void IoHwAb_FanInit(void)
{
    IoHwAb_FanRpm       = 0u;
    IoHwAb_FanIdleCalls = 0u;
    IoHwAb_VsHead       = 0u;
    IoHwAb_VsCount      = 0u;
    IoHwAb_VsMv         = IOHWAB_FAN_VS_INVALID;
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

uint16_t IoHwAb_FanPeekSupplyMv(void)
{
    return IoHwAb_VsMv;
}

uint16_t IoHwAb_FanGetSupplyMv(void)
{
    Adc_ValueGroupType raw;
    uint32_t           sum;
    uint8_t            i;
    uint8_t            saturated = 0u;

    /* 1. 지난 호출에서 시작한 변환 결과 (약 21 µs라 10 ms 뒤면 끝나 있음) */
    if (Adc_ReadGroup(AdcConf_AdcGroup_FanSupply, &raw) == E_OK)
    {
        IoHwAb_VsRaw[IoHwAb_VsHead] = raw;
        IoHwAb_VsHead = (uint8_t)((IoHwAb_VsHead + 1u) % IOHWAB_FAN_VS_AVG_SAMPLES);
        if (IoHwAb_VsCount < IOHWAB_FAN_VS_AVG_SAMPLES)
        {
            IoHwAb_VsCount++;
        }
    }

    /* 2. 다음 변환 시작 (Adc가 보정에 실패했으면 무시됨 → 값이 안 쌓여서 무효 유지) */
    Adc_StartGroupConversion(AdcConf_AdcGroup_FanSupply);

    /* 3. 평균 → mV. 하나라도 끝까지 찼으면(입력이 범위 밖) 무효 */
    if (IoHwAb_VsCount == 0u)
    {
        IoHwAb_VsMv = IOHWAB_FAN_VS_INVALID;
    }
    else
    {
        sum = 0u;
        for (i = 0u; i < IoHwAb_VsCount; i++)
        {
            sum += IoHwAb_VsRaw[i];
            if (IoHwAb_VsRaw[i] >= ADC_RESOLUTION_MAX)
            {
                saturated = 1u;
            }
        }
        if (saturated != 0u)
        {
            IoHwAb_VsMv = IOHWAB_FAN_VS_INVALID;
        }
        else
        {
            /* 두 단계로 32비트 안에서 계산: 핀 전압(≤ 3300) → 분압 전 전압.
             * 8 × 4094 × 3300 = 약 1.1e8, 3300 × 20000 = 6.6e7 (둘 다 2^32 안) */
            uint32_t pin_mv = (sum * IOHWAB_FAN_VS_VREF_MV) / ((uint32_t)IoHwAb_VsCount * ADC_RESOLUTION_MAX);
            uint32_t mv     = (pin_mv * (IOHWAB_FAN_VS_R1_OHM + IOHWAB_FAN_VS_R2_OHM)) / IOHWAB_FAN_VS_R2_OHM;
            IoHwAb_VsMv = (mv >= IOHWAB_FAN_VS_INVALID) ? (uint16_t)(IOHWAB_FAN_VS_INVALID - 1u) : (uint16_t)mv;
        }
    }
    return IoHwAb_VsMv;
}
