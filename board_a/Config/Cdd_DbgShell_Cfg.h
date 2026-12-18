#ifndef CDD_DBGSHELL_CFG_H
#define CDD_DBGSHELL_CFG_H

/*
 * Debug shell on USART2 (ST-LINK virtual COM, 115200 8N1).
 * At 115200 baud one byte takes 86.8 us (10 bits), so 11.5 bytes arrive per ms (calc).
 */

/*
 * RX: DMA circular buffer, read every 10 ms by Cdd_DbgShell_MainFunction.
 * A full-speed burst brings 10 ms x 11.5 B/ms = 116 B per read (calc); 256 B leaves room for
 * one late Task_10ms of about 22 ms before old bytes are overwritten.
 */
#define CDD_DBGSHELL_RX_BUF_SIZE        (256U)

/* Longest command line (without the terminator). "fault fixed -100.0" is 18 characters. */
#define CDD_DBGSHELL_LINE_MAX           (40U)

/*
 * TX: lines are queued and sent with blocking HAL_UART_Transmit, at most BUDGET bytes per
 * 10 ms call: 32 B x 86.8 us = 2.8 ms of busy wait per Task_10ms at most (calc).
 * That gives 3.2 kB/s, enough for 'help' (about 0.4 kB) in about 130 ms.
 * When the queue is full, new bytes are dropped and counted (Cdd_DbgShell_Dbg.TxDropCount).
 */
#define CDD_DBGSHELL_TX_BUF_SIZE        (512U)
#define CDD_DBGSHELL_TX_BUDGET_BYTES    (32U)
#define CDD_DBGSHELL_TX_TIMEOUT_MS      (5U)    /* 32 B need 2.8 ms; HAL fails at > timeout */

/* 'watch on' prints one status line per period [ms] (Os tick difference) */
#define CDD_DBGSHELL_WATCH_PERIOD_MS    (1000UL)

/* Accepted range of 'fault fixed' [0.1 degC]. Wider than the sensor range on purpose:
   150.0 degC must get through to test the TempSensor range check. */
#define CDD_DBGSHELL_FIXED_MIN_DECI     (-1000)
#define CDD_DBGSHELL_FIXED_MAX_DECI     (2000)

#endif /* CDD_DBGSHELL_CFG_H */
