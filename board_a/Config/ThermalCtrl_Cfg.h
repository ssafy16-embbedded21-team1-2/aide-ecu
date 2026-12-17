#ifndef THERMALCTRL_CFG_H
#define THERMALCTRL_CFG_H

#include "Std_Types.h"

/* STD_ON:  demo curve, every zone can be reached by warming the sensor by hand
   STD_OFF: product-like curve, same shape at higher temperatures */
#define THERMALCTRL_DEMO_CURVE              STD_ON

/* Lowest duty while the fan runs [%]. PROVISIONAL until the fan is measured on board B. */
#define THERMALCTRL_DUTY_MIN_PCT            (30U)
/* Full cooling: end of the curve, boot and failsafe [%] */
#define THERMALCTRL_DUTY_MAX_PCT            (100U)

/* Fan curve { [0.1 degC], [%] }, temperatures strictly rising, duty never falling.
   Below the first point: 0 %. Between points: linear. From the last point on: its duty. */
#if (THERMALCTRL_DEMO_CURVE == STD_ON)
#define THERMALCTRL_CURVE_POINTS \
    { 270, THERMALCTRL_DUTY_MIN_PCT }, \
    { 300, 70U }, \
    { 330, THERMALCTRL_DUTY_MAX_PCT }
#define THERMALCTRL_WARN_DECI_DEGC          (300)
#define THERMALCTRL_OVERHEAT_DECI_DEGC      (330)
#else
#define THERMALCTRL_CURVE_POINTS \
    { 350, THERMALCTRL_DUTY_MIN_PCT }, \
    { 450, 70U }, \
    { 550, THERMALCTRL_DUTY_MAX_PCT }
#define THERMALCTRL_WARN_DECI_DEGC          (450)
#define THERMALCTRL_OVERHEAT_DECI_DEGC      (550)
#endif

/* Fan-on, warning and overheat switch on at the threshold and off below (threshold - this) [0.1 degC].
   Keep it small: the fan must be able to stop at room temperature (26.1 degC measured, demo fan-on 27.0). */
#define THERMALCTRL_HYST_DECI_DEGC          (5)

#endif /* THERMALCTRL_CFG_H */
