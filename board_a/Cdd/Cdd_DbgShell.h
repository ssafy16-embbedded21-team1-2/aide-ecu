#ifndef CDD_DBGSHELL_H
#define CDD_DBGSHELL_H

/*
 * CDD debug shell on USART2: a small command line for bench tests.
 * It is the entry of the fault injection (F-10); the test sequence itself (which fault, how
 * long) is run by a PC script that sends the same commands a person would type.
 *
 *   help                       command list
 *   status                     one status line
 *   watch on | watch off       status line every second
 *   fault noresp               sensor gives no value
 *   fault fixed <degC>         sensor gives a set value, e.g. 31.0 or 150.0
 *   fault stuck                value frozen at the last real one
 *   fault stop                 end the injection
 *
 * RX: DMA circular buffer (USART2_RX, DMA1 Channel 6), polled, no ISR of its own.
 * TX: blocking, a few bytes per call (see Cdd_DbgShell_Cfg.h).
 */

/* After MX_USART2_UART_Init and MX_DMA_Init: starts the DMA reception, queues the banner */
void Cdd_DbgShell_Init(void);

/* Call every 10 ms (Task_10ms): reads new bytes, echoes, runs commands, sends queued output */
void Cdd_DbgShell_MainFunction(void);

#endif /* CDD_DBGSHELL_H */
