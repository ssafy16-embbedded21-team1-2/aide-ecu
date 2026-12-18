#include "BoardB_Dbg.h"
#include "usart.h"
#include "Os.h"
#include "Can.h"
#include "Com.h"
#include "FanCtrl.h"
#include "Dcm.h"
#include "Icu.h"
#include "IoHwAb_Fan.h"
#include <stdio.h>
#include <string.h>

#define LOG_PERIOD_100MS       5u    /* 5 x 100 ms = 500 ms */
#define SELFTEST_STEP_100MS   20u    /* 20 x 100 ms = 2 s per scenario step */

#if BOARDB_LOG
static void Log_Write(const char *s)
{
    (void)HAL_UART_Transmit(&huart2, (uint8_t *)s, (uint16_t)strlen(s), 50u);
}

static uint32_t Log_Now(void)
{
    TickType now = 0u;

    (void)GetCounterValue(OsCounter_SysTick, &now);   /* 1 tick = 1 ms since StartOS */
    return (uint32_t)now;
}

static void Log_Status(const char *tag)
{
    char                buf[176];
    Can_ErrorStatusType err = {0};

    (void)Can_GetErrorStatus(CanConf_CanController_0, &err);
    (void)snprintf(buf, sizeof(buf),
                   "[%6lu] %-6s st=%u duty=%3u rpm=%5u vs=%5umV per=%7luus rej=%lu fault=0x%02X inv=%lu | tx=%lu conf=%lu fail=%lu | tec=%u rec=%u\r\n",
                   (unsigned long)Log_Now(), tag,
                   (unsigned)FanCtrl_State, (unsigned)FanCtrl_AppliedDuty,
                   (unsigned)IoHwAb_FanPeekRpm(), (unsigned)IoHwAb_FanPeekSupplyMv(), (unsigned long)Icu_GetTimeElapsed(IcuConf_IcuChannel_Hall),
                   (unsigned long)Icu_GetRejectedEdges(IcuConf_IcuChannel_Hall),
                   (unsigned)FanCtrl_FaultFlags,
                   (unsigned long)FanCtrl_InvalidCmdCount,
                   (unsigned long)Com_TxOkCount, (unsigned long)Com_TxConfCount, (unsigned long)Com_TxFailCount,
                   (unsigned)err.tec, (unsigned)err.rec);
    Log_Write(buf);
}

static uint8_t Log_LastState = 0xFFu;
static uint8_t Log_LastFault = 0xFFu;
static uint32_t Log_LastDiagRx = 0u;          /* 추가 */
static uint8_t Log_Count100ms = 0u;
#endif

#if BOARDB_SELFTEST
/* mode: 0 = send nothing, 1 = valid, 2 = duty 101, 3 = repeat last alive */
typedef struct { uint8_t mode; uint8_t duty; const char *name; } SelfTest_StepType;

static const SelfTest_StepType SelfTest_Steps[] =
{
    { 1u, 60u, "valid 60%      -> RUN 60" },
    { 1u,  0u, "valid 0%       -> STOP" },
    { 0u,  0u, "no command     -> FAILSAFE after 300 ms" },
    { 1u, 60u, "resume 60%     -> RUN after 3 frames" },
    { 2u,  0u, "duty 101       -> ignored, FAILSAFE" },
    { 1u, 40u, "valid 40%      -> RUN 40 after 3 frames" },
    { 3u, 40u, "repeat alive   -> ignored, FAILSAFE" },
    { 1u, 60u, "valid 60%      -> RUN 60 after 3 frames" },
};
#define SELFTEST_NUM_STEPS  (sizeof(SelfTest_Steps) / sizeof(SelfTest_Steps[0]))

static uint8_t  SelfTest_Alive    = 0u;
static uint32_t SelfTest_Count100 = 0u;
static uint8_t  SelfTest_LastStep = 0xFFu;

static void SelfTest_SendCmd(const SelfTest_StepType *step)
{
    uint8_t     data[8] = {0u};
    Can_PduType pdu;

    if (step->mode == 0u)
    {
        return;
    }
    data[0] = (step->mode == 2u) ? 101u : step->duty;
    if (step->mode == 3u)
    {
        data[7] = (uint8_t)(SelfTest_Alive - 1u);   /* same value as the last frame */
    }
    else
    {
        data[7] = SelfTest_Alive++;
    }

    pdu.swPduHandle = 0xFFu;    /* not a ComStack PDU: CanIf ignores its confirmation */
    pdu.length      = 8u;
    pdu.id          = 0x100u;   /* A_FAN_CMD, received back through loopback */
    pdu.sdu         = data;
    (void)Can_Write(CanConf_CanHardwareObject_Tx, &pdu);
}
#endif

void BoardB_Dbg_Init(void)
{
#if BOARDB_LOG
    Log_Write("\r\n=== AIDE board B start (Os) ===\r\n");
#endif
}

void BoardB_Dbg_MainFunction10ms(void)
{
#if BOARDB_LOG
    if ((FanCtrl_State != Log_LastState) || (FanCtrl_FaultFlags != Log_LastFault))   /* 조건 추가 */
    {
        Log_LastState = FanCtrl_State;
        Log_LastFault = FanCtrl_FaultFlags;                                           /* 추가 */
        Log_Status("CHANGE");
    }
    if (Dcm_RxCount != Log_LastDiagRx)
    {
        char buf[96];
        Log_LastDiagRx = Dcm_RxCount;
        (void)snprintf(buf, sizeof(buf), "[%6lu] DIAG   item=0x%02X result=%u | rx=%lu txok=%lu conf=%lu drop=%lu\r\n",
                       (unsigned long)Log_Now(), (unsigned)Dcm_LastItem, (unsigned)Dcm_LastResult,
                       (unsigned long)Dcm_RxCount, (unsigned long)Dcm_TxOkCount,
                       (unsigned long)Dcm_TxConfCount, (unsigned long)Dcm_DropCount);
        Log_Write(buf);
    }
#endif
}

void BoardB_Dbg_MainFunction100ms(void)
{
#if BOARDB_SELFTEST
    {
        uint8_t step = (uint8_t)((SelfTest_Count100 / SELFTEST_STEP_100MS) % SELFTEST_NUM_STEPS);

        SelfTest_Count100++;
        if (step != SelfTest_LastStep)
        {
            SelfTest_LastStep = step;
#if BOARDB_LOG
            {
                char buf[80];
                (void)snprintf(buf, sizeof(buf), "[%6lu] ---- step %u: %s\r\n",
                               (unsigned long)Log_Now(), (unsigned)step, SelfTest_Steps[step].name);
                Log_Write(buf);
            }
#endif
        }
        SelfTest_SendCmd(&SelfTest_Steps[step]);
    }
#endif

#if BOARDB_LOG
    Log_Count100ms++;
    if (Log_Count100ms >= LOG_PERIOD_100MS)
    {
        Log_Count100ms = 0u;
        Log_Status("");
    }
#endif
}
