/*
 * Monitor SWC: watches B_FAN_STATUS (0x340) from board B.
 * Uses RTE calls only: no Com, no CanIf, no HAL.
 *
 *   valid frame   : alive_cnt differs from the last valid one (the very first frame is always valid)
 *   invalid frame : alive_cnt repeated (board B re-sends a stale buffer) -> dropped, timer not refreshed
 *   timeout       : no valid frame for FANMONITOR_RX_TIMEOUT_MS -> FAN_STATUS_TIMEOUT (bit 2)
 *   recovery      : FANMONITOR_RECOVER_FRAMES valid frames in a row -> bit cleared
 *
 * DLC != 8 and unknown IDs never get here: CanIf drops them.
 * The timer runs from boot, so a board B that never sends times out too.
 * The last valid alive_cnt is kept across a timeout: a board B stuck on one alive value stays
 * timed out instead of recovering on its next (identical) frame.
 * A timeout changes no control output: board A keeps sending its fan command and board B
 * runs its own failsafe (D-025). fan_state, board B fault_flags and duty (bits 3, 4) come later.
 */
#include <stdbool.h>
#include "Rte_FanMonitor.h"
#include "FanMonitor_Cfg.h"

_Static_assert(FANMONITOR_RX_TIMEOUT_MS > FANMONITOR_RX_PERIOD_MS,
               "timeout must be longer than one period");
_Static_assert(FANMONITOR_RECOVER_FRAMES >= 1U, "at least one valid frame is needed to recover");

/* Debug counters (Live Expressions) */
volatile uint32_t FanMonitor_ValidCount     = 0U;   /* valid frames */
volatile uint32_t FanMonitor_InvalidCount   = 0U;   /* frames dropped: alive_cnt repeated */
volatile uint32_t FanMonitor_AliveSkipCount = 0U;   /* valid frames with alive_cnt jumping more than 1 */
volatile uint32_t FanMonitor_TimeoutCount   = 0U;   /* entries into FAN_STATUS_TIMEOUT */

static bool                 FanMonitor_Started   = false;
static uint32_t             FanMonitor_LastValidMs = 0U;
static bool                 FanMonitor_HaveAlive = false;
static uint8_t              FanMonitor_LastAlive = 0U;
static bool                 FanMonitor_TimedOut  = false;
static uint8_t              FanMonitor_RecoverRun = 0U;    /* valid frames in a row while timed out */
static FanMonitorStatusType FanMonitor_Out       = { { 0U, 0U, B_FAN_STATE_INIT, 0U, 0U }, false, 0U };

static void FanMonitor_OnValidFrame(const BFanStatusFrameType *Frame, uint32_t NowMs)
{
    if (FanMonitor_HaveAlive && (Frame->AliveCnt != (uint8_t)(FanMonitor_LastAlive + 1U))) {
        FanMonitor_AliveSkipCount++;                /* accepted, only counted (same rule as board B) */
    }

    if (FanMonitor_TimedOut) {
        if ((FanMonitor_RecoverRun > 0U) &&
            ((uint32_t)(NowMs - FanMonitor_LastValidMs) > FANMONITOR_RECOVER_GAP_MS)) {
            FanMonitor_RecoverRun = 0U;             /* a gap breaks the run */
        }
        FanMonitor_RecoverRun++;
        if (FanMonitor_RecoverRun >= FANMONITOR_RECOVER_FRAMES) {
            FanMonitor_TimedOut   = false;
            FanMonitor_RecoverRun = 0U;
        }
    }

    FanMonitor_LastAlive   = Frame->AliveCnt;
    FanMonitor_HaveAlive   = true;
    FanMonitor_LastValidMs = NowMs;
    FanMonitor_Out.Frame   = *Frame;
    FanMonitor_ValidCount++;
}

void FanMonitor_Run10ms(void)
{
    BFanStatusFrameType frame;
    uint32_t            nowMs;

    if (Rte_Call_RpOsTime_GetMs(&nowMs) != E_OK) {
        return;                                     /* no time: keep the last output */
    }
    if (!FanMonitor_Started) {
        FanMonitor_LastValidMs = nowMs;             /* timeout counts from the first run (boot) */
        FanMonitor_Started     = true;
    }

    if (Rte_Read_RpBFanStatus_Frame(&frame) == E_OK) {
        if (FanMonitor_HaveAlive && (frame.AliveCnt == FanMonitor_LastAlive)) {
            FanMonitor_InvalidCount++;
            FanMonitor_RecoverRun = 0U;
        } else {
            FanMonitor_OnValidFrame(&frame, nowMs);
        }
    }

    /* Only checked while not timed out: once latched, only valid frames clear it,
       so the 32-bit ms difference can never wrap into a false recovery */
    if ((!FanMonitor_TimedOut) &&
        ((uint32_t)(nowMs - FanMonitor_LastValidMs) >= FANMONITOR_RX_TIMEOUT_MS)) {
        FanMonitor_TimedOut   = true;
        FanMonitor_RecoverRun = 0U;
        FanMonitor_TimeoutCount++;
    }

    FanMonitor_Out.FrameValid = FanMonitor_HaveAlive && (!FanMonitor_TimedOut);
    FanMonitor_Out.FaultFlags = FanMonitor_TimedOut ? A_FAULT_FAN_STATUS_TIMEOUT : 0U;
    (void)Rte_Write_PpFanMonitor_Value(&FanMonitor_Out);
}