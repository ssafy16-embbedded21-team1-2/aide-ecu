#ifndef CDD_FAULTINJ_CFG_H
#define CDD_FAULTINJ_CFG_H

#include "Std_Types.h"

/*
 * Fault injection mode (function spec F-10, D-039). STD_OFF removes every injection path:
 * the API stays, but nothing can be started and IoHwAb always gets the real sensor value.
 * Turn it off for a build that leaves the bench.
 */
#define CDD_FAULTINJ_ENABLED            STD_ON

/*
 * An injection ends by itself after this time [ms] even if nobody stops it, so a
 * forgotten test cannot leave the ECU reporting TEST with a fake temperature.
 * Measured with the Os tick (1 ms), checked once per Task_100ms -> real end 60.0..60.1 s.
 */
#define CDD_FAULTINJ_TIMEOUT_MS         (60000UL)

#endif /* CDD_FAULTINJ_CFG_H */
