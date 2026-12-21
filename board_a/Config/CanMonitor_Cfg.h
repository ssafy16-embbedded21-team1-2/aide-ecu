#ifndef CANMONITOR_CFG_H
#define CANMONITOR_CFG_H

/* A_THERMAL_STATUS frames that must go out after a bus-off before CAN_BUS_OFF (bit 5) is cleared.
   The message is sent every 100 ms, so 50 frames = about 5 s (CAN matrix, same value as board B). */
#define CANMONITOR_HOLD_FRAMES          (50U)

#endif /* CANMONITOR_CFG_H */
