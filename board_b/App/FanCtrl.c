/*
 * FanCtrl.c
 */

#include "FanCtrl.h"
#include "Com.h"
#include "CanIf.h"
#include "IoHwAb_Fan.h"

#define FANCTRL_PERIOD_MS          10u
#define FANCTRL_CMD_TIMEOUT_TICKS  (300u / FANCTRL_PERIOD_MS)  /* 300 ms (통합안 8절) */
#define FANCTRL_RECOVER_FRAMES     3u                          /* 유효 프레임 3개 연속이면 복귀 */
#define FANCTRL_RECOVER_GAP_TICKS  (150u / FANCTRL_PERIOD_MS)  /* 1.5주기 넘게 비면 연속이 끊긴 것으로 봄 */
#define FANCTRL_FAILSAFE_DUTY      100u
#define FANCTRL_MAX_DUTY           100u

/* NO_ROTATION 판정 (임시값: 통합안 11절 17번, 듀티별 RPM 표를 잰 뒤 확정) */
#define FANCTRL_NOROT_MIN_DUTY     60u                         /* 이 듀티 이상일 때만 판정 (실측 출발 약 50 %) */
#define FANCTRL_NOROT_SET_TICKS    (1000u / FANCTRL_PERIOD_MS) /* rpm 0이 1 s 이어지면 고장 (IoHwAb 0.5 s 포함 약 1.5 s) */
#define FANCTRL_NOROT_CLEAR_TICKS  (300u / FANCTRL_PERIOD_MS)  /* rpm이 0.3 s 이어지면 해제 */

/* CAN_BUS_OFF 유지: 복구 뒤 B_FAN_STATUS를 이만큼 보낼 때까지 1 (100 ms × 50 = 약 5 s) */
#define FANCTRL_BUSOFF_HOLD_FRAMES 50u

volatile uint8_t  FanCtrl_State;
volatile uint8_t  FanCtrl_AppliedDuty;
volatile uint8_t  FanCtrl_FaultFlags;
volatile uint32_t FanCtrl_InvalidCmdCount;
volatile uint32_t FanCtrl_AliveSkipCount;
volatile uint32_t FanCtrl_NoRotationCount;
volatile uint32_t FanCtrl_BusOffSeenCount;

static uint8_t  FanCtrl_CmdDuty;        /* 마지막 유효 명령 듀티 */
static uint8_t  FanCtrl_LastAlive;
static uint8_t  FanCtrl_HaveAlive;      /* 0 = 아직 비교할 alive 없음 */
static uint16_t FanCtrl_NoCmdTicks;     /* 마지막 유효 프레임 뒤 지난 주기 수 */
static uint8_t  FanCtrl_ValidRun;       /* 연속 유효 프레임 수 */
static uint16_t FanCtrl_NoRotTicks;     /* 판정 조건(듀티 충분, rpm 0)이 이어진 주기 수 */
static uint16_t FanCtrl_RotTicks;       /* NO_ROTATION 중 rpm > 0이 이어진 주기 수 */
static uint32_t FanCtrl_LastBusOffCount;
static uint32_t FanCtrl_BusOffConfMark; /* 버스오프를 본 시점의 Com_TxConfCount */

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

/* NO_ROTATION: 충분한 듀티를 주는데 rpm 0이 이어지면 1, rpm이 다시 이어지면 0. 듀티는 그대로 유지 */
static void FanCtrl_CheckRotation(uint8_t duty, uint16_t rpm)
{
    if (duty < FANCTRL_NOROT_MIN_DUTY)
    {
        FanCtrl_NoRotTicks  = 0u;                       /* 안 도는 게 정상일 수 있는 듀티 */
        FanCtrl_RotTicks    = 0u;
        FanCtrl_FaultFlags &= (uint8_t)~FAN_FAULT_NO_ROTATION;
    }
    else if ((FanCtrl_FaultFlags & FAN_FAULT_NO_ROTATION) == 0u)
    {
        FanCtrl_NoRotTicks = (rpm == 0u) ? (uint16_t)(FanCtrl_NoRotTicks + 1u) : 0u;
        if (FanCtrl_NoRotTicks >= FANCTRL_NOROT_SET_TICKS)
        {
            FanCtrl_FaultFlags |= FAN_FAULT_NO_ROTATION;
            FanCtrl_NoRotationCount++;
            FanCtrl_RotTicks = 0u;
        }
    }
    else
    {
        FanCtrl_RotTicks = (rpm != 0u) ? (uint16_t)(FanCtrl_RotTicks + 1u) : 0u;
        if (FanCtrl_RotTicks >= FANCTRL_NOROT_CLEAR_TICKS)
        {
            FanCtrl_FaultFlags &= (uint8_t)~FAN_FAULT_NO_ROTATION;
            FanCtrl_NoRotTicks  = 0u;
        }
    }
}

/* CAN_BUS_OFF: CanIf가 센 버스오프가 늘면 1. 복구 뒤 B_FAN_STATUS를 50번 보내면 0 (12/16 결정) */
static void FanCtrl_CheckBusOff(void)
{
    uint32_t count = CanIf_BusOffCount;

    if (count != FanCtrl_LastBusOffCount)
    {
        FanCtrl_LastBusOffCount = count;
        FanCtrl_BusOffConfMark  = Com_TxConfCount;     /* 버스오프 중에는 송신 완료가 늘지 않음 */
        FanCtrl_FaultFlags     |= FAN_FAULT_CAN_BUS_OFF;
        FanCtrl_BusOffSeenCount++;
    }
    else if (((FanCtrl_FaultFlags & FAN_FAULT_CAN_BUS_OFF) != 0u)
             && ((Com_TxConfCount - FanCtrl_BusOffConfMark) >= FANCTRL_BUSOFF_HOLD_FRAMES))
    {
        FanCtrl_FaultFlags &= (uint8_t)~FAN_FAULT_CAN_BUS_OFF;
    }
    else
    {
        /* 유지 */
    }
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
    FanCtrl_NoRotTicks      = 0u;
    FanCtrl_RotTicks        = 0u;
    FanCtrl_NoRotationCount = 0u;
    FanCtrl_BusOffSeenCount = 0u;
    FanCtrl_LastBusOffCount = CanIf_BusOffCount;
    FanCtrl_BusOffConfMark  = 0u;
}

uint16_t FanCtrl_GetCmdAgeTicks(void)
{
    return FanCtrl_NoCmdTicks;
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
    case FAN_STATE_FAULT:                        /* FAULT는 RUN으로 돌려 놓고 4단계에서 다시 정함 */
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

    default:                                     /* TEST: 이후 단계 (PJT-33) */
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
    IoHwAb_FanSetDuty(FanCtrl_AppliedDuty);

    /* 4. 고장 판정: 무회전, 버스오프. 무회전이면 RUN → FAULT (FAILSAFE가 우선, 12/16 결정) */
    rpm = IoHwAb_FanGetRpm();
    FanCtrl_CheckRotation(FanCtrl_AppliedDuty, rpm);
    FanCtrl_CheckBusOff();
    if ((state == FAN_STATE_RUN) && ((FanCtrl_FaultFlags & FAN_FAULT_NO_ROTATION) != 0u))
    {
        state = FAN_STATE_FAULT;
    }
    FanCtrl_State = state;

    /* 5. B_FAN_STATUS 신호 갱신 (전송은 Com_MainFunctionTx) */
    {
        uint8_t duty  = FanCtrl_AppliedDuty;
        uint8_t st    = FanCtrl_State;
        uint8_t fault = FanCtrl_FaultFlags;
        uint16_t vs   = IoHwAb_FanGetSupplyMv();   /* 측정만 (판정에는 아직 안 씀) */
        (void)Com_SendSignal(ComConf_ComSignal_FanRpm,     &rpm);
        (void)Com_SendSignal(ComConf_ComSignal_DutyActual, &duty);
        (void)Com_SendSignal(ComConf_ComSignal_FanState,   &st);
        (void)Com_SendSignal(ComConf_ComSignal_FaultFlags, &fault);
        (void)Com_SendSignal(ComConf_ComSignal_VsMv,       &vs);
    }
}
