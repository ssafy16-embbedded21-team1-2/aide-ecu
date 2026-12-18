#ifndef FANMONITOR_CFG_H
#define FANMONITOR_CFG_H

/* B_FAN_STATUS is sent every 100 ms (CAN matrix) */
#define FANMONITOR_RX_PERIOD_MS         (100U)

/* No valid frame for this long -> FAN_STATUS_TIMEOUT [ms] (CAN matrix: 500 ms = 5 periods).
   A frame with a repeated alive_cnt is not valid, so "alive_cnt stopped" times out the same way. */
#define FANMONITOR_RX_TIMEOUT_MS        (500U)

/* Valid frames in a row needed to clear FAN_STATUS_TIMEOUT. 1 = the first valid frame clears it. */
#define FANMONITOR_RECOVER_FRAMES       (1U)
/* Recovery counting restarts when two valid frames are further apart than this [ms] (1.5 periods) */
#define FANMONITOR_RECOVER_GAP_MS       ((FANMONITOR_RX_PERIOD_MS * 3U) / 2U)

/* ---- Board B fan_state / duty check (only on valid frames) ---- */

/* duty_actual may differ from the commanded duty by this much [%p]. Board B applies the command
   unchanged in STOP/RUN/FAULT, so any difference is a real fault (PROVISIONAL). */
#define FANMONITOR_DUTY_TOLERANCE_PCT   (0U)
/* Valid frames in a row with a duty difference before FAN_DUTY_MISMATCH. Board B reports the
   command of up to about 2 periods ago, so a duty change gives 1~2 mismatching frames. */
#define FANMONITOR_MISMATCH_SET_FRAMES  (5U)

#endif /* FANMONITOR_CFG_H */
