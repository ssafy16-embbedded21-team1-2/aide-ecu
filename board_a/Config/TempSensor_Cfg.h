#ifndef TEMPSENSOR_CFG_H
#define TEMPSENSOR_CFG_H

/* Debounce in runnable calls, 1 call = 100 ms. PROPOSED values, not decided yet. */

/* Consecutive bad samples until the fault is confirmed: 500 ms.
   One bus lock-up with a successful recovery costs 4 bad samples (calc), so it stays below this. */
#define TEMPSENSOR_FAULT_CONFIRM_COUNT      (5U)

/* Consecutive good samples until a confirmed fault is cleared: 300 ms (loose contact must not toggle it) */
#define TEMPSENSOR_FAULT_HEAL_COUNT         (3U)

/* Plausible range = BMP280 operating range -40..85 degC (datasheet, check needed) [0.1 degC] */
#define TEMPSENSOR_MIN_DECI_DEGC            (-400)
#define TEMPSENSOR_MAX_DECI_DEGC            (850)

#endif /* TEMPSENSOR_CFG_H */
