#ifndef BOARDB_DBG_H
#define BOARDB_DBG_H

/* Board B debug helpers: UART2 log and loopback self-test (not part of the ECU function) */

#define BOARDB_LOG       1   /* 1 = UART2(115200) log: state changes + every 500 ms */
#define BOARDB_SELFTEST  0   /* 1 = loopback scenario: fake A_FAN_CMD (0x100). MUST be 0 on the real bus */

void BoardB_Dbg_Init(void);              /* call once before StartOS */
void BoardB_Dbg_MainFunction10ms(void);  /* call at the end of Task_10ms */
void BoardB_Dbg_MainFunction100ms(void); /* call from Task_100ms */

#endif /* BOARDB_DBG_H */
