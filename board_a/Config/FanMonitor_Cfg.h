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

#endif /* FANMONITOR_CFG_H */
