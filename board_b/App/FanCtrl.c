/*
 * FanCtrl.c
 */

#include "FanCtrl.h"
#include "Com.h"
#include "IoHwAb_Fan.h"

#define FANCTRL_PERIOD_MS          10u
#define FANCTRL_CMD_TIMEOUT_TICKS  (300u / FANCTRL_PERIOD_MS)  /* 300 ms (통합안 8절) */
#define FANCTRL_RECOVER_FRAMES     3u                          /* 유효 프레임 3개 연속이면 복귀 */
#define FANCTRL_RECOVER_GAP_TICKS  (150u / FANCTRL_PERIOD_MS)  /* 1.5주기 넘게 비면 연속이 끊긴 것으로 봄 */
#define FANCTRL_FAILSAFE_DUTY      100u
#define FANCTRL_MAX_DUTY           100u

volatile uint8_t  FanCtrl_State;
volatile uint8_t  FanCtrl_AppliedDuty;
volatile uint8_t  FanCtrl_FaultFlags;
volatile uint32_t FanCtrl_InvalidCmdCount;
volatile uint32_t FanCtrl_AliveSkipCount;

static uint8_t  FanCtrl_CmdDuty;        /* 마지막 유효 명령 듀티 */
static uint8_t  FanCtrl_LastAlive;
static uint8_t  FanCtrl_HaveAlive;      /* 0 = 아직 비교할 alive 없음 */
static uint16_t FanCtrl_NoCmdTicks;     /* 마지막 유효 프레임 뒤 지난 주기 수 */
static uint8_t  FanCtrl_ValidRun;       /* 연속 유효 프레임 수 */

/* 새 A_FAN_CMD를 읽고 유효하면 1 */
static uint8_t FanCtrl_ReadCommand(void)
{
    uint8_t duty;
    uint8_t alive;

    if (Com_GetRxUpdate(PduConf_RxPdu_A_FAN_CMD) == 0u)
    {
        return 0u;
    }
    (void)Com_ReceiveSignal(ComConf_ComSignal_DutyTarget, &duty);
    (void)Com_ReceiveSignal(ComConf_ComSignal_CmdAlive,   &alive);

    /* 무효: 듀티 > 100, 또는 alive가 직전과 같음(보드 A 멈춤). 버리고 타이머 갱신 안 함 */
    if ((duty > FANCTRL_MAX_DUTY) ||
        ((FanCtrl_HaveAlive != 0u) && (alive == FanCtrl_LastAlive)))
    {
        FanCtrl_InvalidCmdCount++;
        return 0u;
    }

    /* alive 건너뜀은 받아들이고 횟수만 셈 */
    if ((FanCtrl_HaveAlive != 0u) && (alive != (uint8_t)(FanCtrl_LastAlive + 1u)))
    {
        FanCtrl_AliveSkipCount++;
    }
    FanCtrl_LastAlive = alive;
    FanCtrl_HaveAlive = 1u;
    FanCtrl_CmdDuty   = duty;
    return 1u;
}

static uint8_t FanCtrl_NormalState(void)
{
    return (FanCtrl_CmdDuty > 0u) ? FAN_STATE_RUN : FAN_STATE_STOP;
}

void FanCtrl_Init(void)
{
    FanCtrl_State           = FAN_STATE_INIT;
    FanCtrl_AppliedDuty     = 0u;
    FanCtrl_FaultFlags      = 0u;
    FanCtrl_InvalidCmdCount = 0u;
    FanCtrl_AliveSkipCount  = 0u;
    FanCtrl_CmdDuty         = 0u;
    FanCtrl_LastAlive       = 0u;
    FanCtrl_HaveAlive       = 0u;
    FanCtrl_NoCmdTicks      = 0u;
    FanCtrl_ValidRun        = 0u;
}

void FanCtrl_MainFunction(void)
{
    uint8_t  valid = FanCtrl_ReadCommand();
    uint8_t  state = FanCtrl_State;
    uint16_t rpm;

    /* 1. 명령 감시 */
    if (valid != 0u)
    {
        FanCtrl_NoCmdTicks = 0u;
        if (FanCtrl_ValidRun < 0xFFu) { FanCtrl_ValidRun++; }
    }
    else
    {
        if (FanCtrl_NoCmdTicks < 0xFFFFu) { FanCtrl_NoCmdTicks++; }
        if (FanCtrl_NoCmdTicks > FANCTRL_RECOVER_GAP_TICKS)
        {
            FanCtrl_ValidRun = 0u;   /* 공백이 생기면 연속 카운트 처음부터 */
        }
    }

    /* 2. 상태 전이 */
    switch (state)
    {
    case FAN_STATE_INIT:
    case FAN_STATE_STOP:
    case FAN_STATE_RUN:
        if (FanCtrl_NoCmdTicks >= FANCTRL_CMD_TIMEOUT_TICKS)
        {
            state = FAN_STATE_FAILSAFE;          /* 부팅 뒤 명령이 한 번도 안 와도 여기로 */
            FanCtrl_ValidRun = 0u;
        }
        else if ((state != FAN_STATE_INIT) || (valid != 0u))
        {
            state = FanCtrl_NormalState();
        }
        break;

    case FAN_STATE_FAILSAFE:
        if (FanCtrl_ValidRun >= FANCTRL_RECOVER_FRAMES)
        {
            state = FanCtrl_NormalState();
        }
        break;

    default:                                     /* FAULT, TEST: 이후 단계 (PJT-33) */
        state = FAN_STATE_FAILSAFE;
        break;
    }

    /* 3. 출력 */
    if (state == FAN_STATE_FAILSAFE)
    {
        FanCtrl_AppliedDuty = FANCTRL_FAILSAFE_DUTY;
        FanCtrl_FaultFlags |= FAN_FAULT_CMD_TIMEOUT;
    }
    else
    {
        FanCtrl_AppliedDuty = (state == FAN_STATE_INIT) ? 0u : FanCtrl_CmdDuty;
        FanCtrl_FaultFlags &= (uint8_t)~FAN_FAULT_CMD_TIMEOUT;
    }
    FanCtrl_State = state;
    IoHwAb_FanSetDuty(FanCtrl_AppliedDuty);

    /* 4. B_FAN_STATUS 신호 갱신 (전송은 Com_MainFunctionTx) */
    rpm = IoHwAb_FanGetRpm();
    {
        uint8_t duty  = FanCtrl_AppliedDuty;
        uint8_t st    = FanCtrl_State;
        uint8_t fault = FanCtrl_FaultFlags;
        (void)Com_SendSignal(ComConf_ComSignal_FanRpm,     &rpm);
        (void)Com_SendSignal(ComConf_ComSignal_DutyActual, &duty);
        (void)Com_SendSignal(ComConf_ComSignal_FanState,   &st);
        (void)Com_SendSignal(ComConf_ComSignal_FaultFlags, &fault);
    }
}
