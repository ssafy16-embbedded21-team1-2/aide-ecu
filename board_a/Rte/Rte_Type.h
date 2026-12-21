#ifndef RTE_TYPE_H
#define RTE_TYPE_H

/* Application data types shared by the SWCs (in AUTOSAR: generated from the port interfaces) */

#include <stdbool.h>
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
#define A_FAULT_FAN_STATUS_TIMEOUT  ((AFaultFlagsType)0x04U)        /* FanMonitor: no valid B_FAN_STATUS */
#define A_FAULT_FAN_FAULT_REPORTED  ((AFaultFlagsType)0x08U)        /* FanMonitor: board B reports a fault */
#define A_FAULT_FAN_DUTY_MISMATCH   ((AFaultFlagsType)0x10U)        /* FanMonitor: duty_actual != command */
#define A_FAULT_CAN_BUS_OFF         ((AFaultFlagsType)0x20U)        /* CanMonitor: bus-off, held until 50 A_THERMAL_STATUS frames went out after recovery */
/* bit 6 TASK_OVERRUN is only a candidate, bit 7 reserved */

/* Duty, states and faults travel as one element, so both CAN messages show the same period */
typedef struct
{
    uint8_t          DutyTargetPct;         /* [%] 0..100 */
    AStateType       AState;
    ThermalStateType ThermalState;
    AFaultFlagsType  FaultFlags;            /* thermal part only (TEMP_SENSOR); the Rte ORs in the fan and CAN bits */
} ThermalStatusType;

/* ---- Board B fan status (B_FAN_STATUS 0x340) ---- */

/* fan_state: same numbers as B_FAN_STATUS byte 3 in the CAN matrix */
typedef uint8_t BFanStateType;
#define B_FAN_STATE_INIT            ((BFanStateType)0U)
#define B_FAN_STATE_STOP            ((BFanStateType)1U)
#define B_FAN_STATE_RUN             ((BFanStateType)2U)
#define B_FAN_STATE_FAULT           ((BFanStateType)3U)
#define B_FAN_STATE_TEST            ((BFanStateType)4U)
#define B_FAN_STATE_FAILSAFE        ((BFanStateType)5U)             /* command lost, board B runs 100 % */

/* One received frame, all signals of the same frame */
typedef struct
{
    uint16_t      FanRpm;                   /* [rpm] */
    uint8_t       DutyActualPct;            /* [%] duty board B applies */
    BFanStateType FanState;
    uint8_t       BFaultFlags;              /* board B bits (NO_ROTATION, CMD_TIMEOUT, ...) */
    uint8_t       AliveCnt;
} BFanStatusFrameType;

/* FanMonitor output: last valid frame and the board A fault bits it decided */
typedef struct
{
    BFanStatusFrameType Frame;              /* last valid frame (kept during a timeout) */
    bool                FrameValid;         /* false before the first valid frame and while timed out */
    AFaultFlagsType     FaultFlags;         /* FanMonitor bits only (A_FAULT_FAN_MASK) */
} FanMonitorStatusType;

/* The fan bits of A_THERMAL_STATUS fault_flags that FanMonitor owns */
#define A_FAULT_FAN_MASK            ((AFaultFlagsType)(A_FAULT_FAN_STATUS_TIMEOUT | \
                                                       A_FAULT_FAN_FAULT_REPORTED | \
                                                       A_FAULT_FAN_DUTY_MISMATCH))

/* ---- CAN controller status (CanMonitor input and output) ---- */

/* Both counters travel as one element, so a reader never mixes two reads */
typedef struct
{
    uint32_t BusOffCount;                   /* bus-off events seen since boot */
    uint32_t StatusTxConfCount;             /* A_THERMAL_STATUS frames that went out on the bus since boot */
} CanStatusType;

/* CanMonitor output: the board A fault bit it decided */
typedef struct
{
    AFaultFlagsType FaultFlags;             /* CanMonitor bits only (A_FAULT_CAN_MASK) */
} CanMonitorStatusType;

/* The CAN bit of A_THERMAL_STATUS fault_flags that CanMonitor owns */
#define A_FAULT_CAN_MASK            ((AFaultFlagsType)A_FAULT_CAN_BUS_OFF)

#endif /* RTE_TYPE_H */
