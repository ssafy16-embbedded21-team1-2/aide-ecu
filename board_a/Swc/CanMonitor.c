/*
 * Monitor SWC: reports a CAN bus-off of board A in A_THERMAL_STATUS fault_flags bit 5 (CAN_BUS_OFF).
 * Uses RTE calls only: no Can, no CanIf, no Com.
 *
 * The recovery itself is done by the hardware (ABOM), nothing here restarts the controller.
 * No frame can be sent during a bus-off, so the report can only be seen after the recovery:
 *   bus-off count rises -> bit 5 = 1, and the number of A_THERMAL_STATUS frames sent so far is stored
 *   frames sent since then reach CANMONITOR_HOLD_FRAMES -> bit 5 = 0
 * A new bus-off while the bit is set restarts the count.
 * Both counters start at 0 at boot and so does this SWC, so a bus-off before the first run is also seen.
 */
#include <stdbool.h>
#include "Rte_CanMonitor.h"
#include "CanMonitor_Cfg.h"

_Static_assert(CANMONITOR_HOLD_FRAMES >= 1U, "at least one frame must go out with the bit set");

/* Debug variables (Live Expressions) */
volatile uint32_t CanMonitor_BusOffSeenCount = 0U;  /* bus-off events this SWC reported */
volatile uint8_t  CanMonitor_BusOffActive    = 0U;  /* 1 while bit 5 is set */

static uint32_t             CanMonitor_LastBusOffCount = 0U;
static uint32_t             CanMonitor_ConfMark        = 0U;   /* frames sent when the bus-off was seen */
static bool                 CanMonitor_BusOff          = false;
static CanMonitorStatusType CanMonitor_Out             = { 0U };

void CanMonitor_Run10ms(void)
{
    CanStatusType can;

    if (Rte_Read_RpCanStatus_Value(&can) != E_OK) {
        return;                                     /* no status: keep the last output */
    }

    if (can.BusOffCount != CanMonitor_LastBusOffCount) {
        CanMonitor_LastBusOffCount = can.BusOffCount;
        CanMonitor_ConfMark        = can.StatusTxConfCount;    /* nothing is sent during a bus-off: count from here */
        CanMonitor_BusOff          = true;
        CanMonitor_BusOffSeenCount++;
    } else if (CanMonitor_BusOff &&
               ((uint32_t)(can.StatusTxConfCount - CanMonitor_ConfMark) >= CANMONITOR_HOLD_FRAMES)) {
        CanMonitor_BusOff = false;
    }

    CanMonitor_BusOffActive   = CanMonitor_BusOff ? 1U : 0U;
    CanMonitor_Out.FaultFlags = CanMonitor_BusOff ? A_FAULT_CAN_BUS_OFF : (AFaultFlagsType)0U;
    (void)Rte_Write_PpCanMonitor_Value(&CanMonitor_Out);
}
