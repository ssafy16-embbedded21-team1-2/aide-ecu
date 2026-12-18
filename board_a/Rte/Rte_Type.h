#ifndef RTE_TYPE_H
#define RTE_TYPE_H

/* Application data types shared by the SWCs (in AUTOSAR: generated from the port interfaces) */

#include "Std_Types.h"

typedef uint8_t AmbientTempStatusType;
#define AMBIENT_TEMP_INIT           ((AmbientTempStatusType)0U)     /* no valid value yet since boot */
#define AMBIENT_TEMP_VALID          ((AmbientTempStatusType)1U)
#define AMBIENT_TEMP_FAULT          ((AmbientTempStatusType)2U)     /* TEMP_SENSOR fault confirmed */

#define AMBIENT_TEMP_INVALID_VALUE  ((int16_t)0x7FFF)               /* same as temp_ambient in the CAN matrix */

/* Value and status travel as one element, so a reader never mixes two periods */
typedef struct
{
    int16_t               ValueDeciDegC;    /* [0.1 degC], AMBIENT_TEMP_INVALID_VALUE unless VALID */
    AmbientTempStatusType Status;
} AmbientTempType;

/* a_state and thermal_state: same numbers as A_THERMAL_STATUS byte 5 in the CAN matrix */
typedef uint8_t AStateType;
#define A_STATE_INIT                ((AStateType)0U)
#define A_STATE_NORMAL              ((AStateType)1U)
#define A_STATE_FAILSAFE            ((AStateType)2U)
#define A_STATE_TEST                ((AStateType)3U)                /* while a fault injection runs (F-10) */

typedef uint8_t ThermalStateType;
#define THERMAL_STATE_NORMAL        ((ThermalStateType)0U)
#define THERMAL_STATE_WARNING       ((ThermalStateType)1U)
#define THERMAL_STATE_OVERHEAT      ((ThermalStateType)2U)
#define THERMAL_STATE_UNKNOWN       ((ThermalStateType)3U)          /* no trusted temperature */

/* fault_flags of A_THERMAL_STATUS byte 6: same bits as the CAN matrix (bit n-1 = fault code n) */
typedef uint8_t AFaultFlagsType;
#define A_FAULT_TEMP_SENSOR         ((AFaultFlagsType)0x01U)        /* temperature fault confirmed (TempSensor FAULT) */
/* bit 1 reserved (vibration sensor not used) */
#define A_FAULT_FAN_STATUS_TIMEOUT  ((AFaultFlagsType)0x04U)        /* not set yet: FanMonitor */
#define A_FAULT_FAN_FAULT_REPORTED  ((AFaultFlagsType)0x08U)        /* not set yet: FanMonitor */
#define A_FAULT_FAN_DUTY_MISMATCH   ((AFaultFlagsType)0x10U)        /* not set yet: FanMonitor */
#define A_FAULT_CAN_BUS_OFF         ((AFaultFlagsType)0x20U)        /* not set yet: bus-off report */
/* bit 6 TASK_OVERRUN is only a candidate, bit 7 reserved */

/* Duty, states and faults travel as one element, so both CAN messages show the same period */
typedef struct
{
    uint8_t          DutyTargetPct;         /* [%] 0..100 */
    AStateType       AState;
    ThermalStateType ThermalState;
    AFaultFlagsType  FaultFlags;            /* thermal part only (TEMP_SENSOR); fan and CAN bits come later */
} ThermalStatusType;

#endif /* RTE_TYPE_H */
