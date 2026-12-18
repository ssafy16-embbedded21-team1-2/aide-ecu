#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "Cdd_DbgShell.h"
#include "Cdd_DbgShell_Cfg.h"
#include "Cdd_FaultInj.h"
#include "Rte_DbgShell.h"
#include "Os.h"         /* GetCounterValue: watch period by Os tick difference */
#include "usart.h"      /* huart2: CubeMX handle, initialised in main() (D-021) */

#define SHELL_PROMPT                "aide> "
#define SHELL_MAX_TOKENS            (3U)
#define SHELL_STATUS_LEN            (160U)    /* longest line is about 115 chars (calc) */

#define ASCII_ETX                   (0x03U)     /* Ctrl-C */
#define ASCII_BS                    (0x08U)
#define ASCII_DEL                   (0x7FU)     /* Backspace key on most terminals */

/* Counters for the debugger; not used by the logic */
typedef struct
{
    uint32_t RxBytes;
    uint16_t Commands;
    uint16_t Errors;                /* commands answered with ERR */
    uint16_t TxDropCount;           /* bytes dropped because the TX queue was full */
    uint16_t TxFailCount;           /* HAL_UART_Transmit not OK (bytes dropped) */
} Cdd_DbgShell_DbgType;

volatile Cdd_DbgShell_DbgType Cdd_DbgShell_Dbg = { 0U, 0U, 0U, 0U, 0U };

/* ---- RX: written by DMA, read here only ---- */
static uint8_t  Shell_RxBuf[CDD_DBGSHELL_RX_BUF_SIZE];
static uint16_t Shell_RxTail  = 0U;     /* next byte to read */
static bool     Shell_RxReady = false;

/* ---- Line editor ---- */
static char     Shell_Line[CDD_DBGSHELL_LINE_MAX + 1U];
static uint8_t  Shell_LineLen = 0U;
static bool     Shell_LastWasCr = false;    /* CR LF counts as one Enter */

/* ---- TX queue (ring) ---- */
static uint8_t  Shell_TxBuf[CDD_DBGSHELL_TX_BUF_SIZE];
static uint16_t Shell_TxHead = 0U;      /* next free slot */
static uint16_t Shell_TxTail = 0U;      /* next byte to send */

/* ---- Watch and timeout notice ---- */
static bool     Shell_WatchOn       = false;
static TickType Shell_WatchLastTick = 0U;
static uint16_t Shell_LastTimeoutCount = 0U;

/* Status line buffer: static, not on the stack (Task_10ms shares the 1 kB main stack) */
static char     Shell_StatusBuf[SHELL_STATUS_LEN];

static const char *const Shell_AStateName[]  = { "INIT", "NORMAL", "FAILSAFE", "TEST" };
static const char *const Shell_ThermalName[] = { "NORMAL", "WARNING", "OVERHEAT", "UNKNOWN" };

/* ======================= output ======================= */

static void Shell_Put(const char *Data, uint16_t Len)
{
    uint16_t i;
    uint16_t next;

    for (i = 0U; i < Len; i++) {
        next = (uint16_t)((Shell_TxHead + 1U) % CDD_DBGSHELL_TX_BUF_SIZE);
        if (next == Shell_TxTail) {
            Cdd_DbgShell_Dbg.TxDropCount++;     /* full: drop the rest, never block */
        } else {
            Shell_TxBuf[Shell_TxHead] = (uint8_t)Data[i];
            Shell_TxHead = next;
        }
    }
}

static void Shell_Puts(const char *Str)
{
    Shell_Put(Str, (uint16_t)strlen(Str));
}

/* Sends at most TX_BUDGET bytes, blocking: bounds the time taken from Task_10ms */
static void Shell_Flush(void)
{
    uint16_t count;

    if (Shell_TxHead == Shell_TxTail) {
        return;
    }
    /* contiguous part only: the wrapped rest goes in the next call */
    count = (Shell_TxHead > Shell_TxTail) ? (uint16_t)(Shell_TxHead - Shell_TxTail)
                                          : (uint16_t)(CDD_DBGSHELL_TX_BUF_SIZE - Shell_TxTail);
    if (count > CDD_DBGSHELL_TX_BUDGET_BYTES) {
        count = CDD_DBGSHELL_TX_BUDGET_BYTES;
    }
    if (HAL_UART_Transmit(&huart2, &Shell_TxBuf[Shell_TxTail], count, CDD_DBGSHELL_TX_TIMEOUT_MS) != HAL_OK) {
        Cdd_DbgShell_Dbg.TxFailCount++;     /* dropped: a stuck UART must not stop the queue */
    }
    Shell_TxTail = (uint16_t)((Shell_TxTail + count) % CDD_DBGSHELL_TX_BUF_SIZE);
}

static void Shell_Prompt(void)
{
    Shell_Puts(SHELL_PROMPT);
}

/* A line that is not an answer (watch, timeout): clear the input line, print, then redraw
   the prompt and what was typed so far. "\033[K" = erase to end of line (VT100). */
static void Shell_PrintAsync(const char *Str)
{
    Shell_Puts("\r\033[K");
    Shell_Puts(Str);
    Shell_Puts("\r\n");
    Shell_Prompt();
    Shell_Put(Shell_Line, Shell_LineLen);
}

/* ======================= formatting / parsing ======================= */

/* [0.1 degC] -> "-12.3" (no float: printf of the nano library has none) */
static void Shell_FormatDeci(int32_t Deci, char *Out, size_t Size)
{
    const uint32_t mag = (Deci < 0) ? (uint32_t)(-Deci) : (uint32_t)Deci;

    (void)snprintf(Out, Size, "%s%lu.%lu", (Deci < 0) ? "-" : "",
                   (unsigned long)(mag / 10U), (unsigned long)(mag % 10U));
}

/* "31", "31.0", "-5.5" -> [0.1 degC]. One decimal at most, nothing else allowed. */
static bool Shell_ParseDeci(const char *Str, int32_t *Deci)
{
    bool    negative = false;
    int32_t whole    = 0;
    int32_t frac     = 0;
    uint8_t digits   = 0U;

    if (*Str == '-') {
        negative = true;
        Str++;
    }
    while ((*Str >= '0') && (*Str <= '9')) {
        if (digits >= 4U) {
            return false;                   /* also keeps whole far from int32 overflow */
        }
        whole = (whole * 10) + (*Str - '0');
        digits++;
        Str++;
    }
    if (digits == 0U) {
        return false;
    }
    if (*Str == '.') {
        Str++;
        if ((*Str < '0') || (*Str > '9')) {
            return false;
        }
        frac = *Str - '0';
        Str++;
    }
    if (*Str != '\0') {
        return false;
    }
    *Deci = (whole * 10) + frac;
    if (negative) {
        *Deci = -*Deci;
    }
    return true;
}

static void Shell_FormatStatus(char *Out, size_t Size)
{
    AmbientTempType         temp    = { AMBIENT_TEMP_INVALID_VALUE, AMBIENT_TEMP_FAULT };
    ThermalStatusType       thermal = { 100U, A_STATE_INIT, THERMAL_STATE_UNKNOWN, 0U };
    Cdd_FaultInj_StatusType fi;
    TickType                now     = 0U;
    char                    tempStr[16];
    char                    faultStr[40];   /* "fixed " + 15 + "C " + 7 + "s" + NUL = 31 */
    char                    valStr[16];
    const char             *aName;
    const char             *thName;

    (void)Rte_DbgShell_ReadStatus(&temp, &thermal);
    Cdd_FaultInj_GetStatus(&fi);
    (void)GetCounterValue(OsCounter_SysTick, &now);

    if (temp.Status == AMBIENT_TEMP_VALID) {
        Shell_FormatDeci(temp.ValueDeciDegC, tempStr, sizeof(tempStr));
        (void)strncat(tempStr, "C", sizeof(tempStr) - strlen(tempStr) - 1U);
    } else if (temp.Status == AMBIENT_TEMP_INIT) {
        (void)snprintf(tempStr, sizeof(tempStr), "init");
    } else {
        (void)snprintf(tempStr, sizeof(tempStr), "----");     /* FAULT: no trusted value */
    }

    if (fi.Fault == CDD_FAULTINJ_TEMP_NO_RESPONSE) {
        (void)snprintf(faultStr, sizeof(faultStr), "noresp %lus", (unsigned long)(fi.RemainingMs / 1000U));
    } else if (fi.Fault == CDD_FAULTINJ_TEMP_FIXED) {
        Shell_FormatDeci(fi.TempDeciDegC, valStr, sizeof(valStr));
        (void)snprintf(faultStr, sizeof(faultStr), "fixed %sC %lus", valStr, (unsigned long)(fi.RemainingMs / 1000U));
    } else if (fi.Fault == CDD_FAULTINJ_TEMP_STUCK) {
        (void)snprintf(faultStr, sizeof(faultStr), "stuck %lus", (unsigned long)(fi.RemainingMs / 1000U));
    } else {
        (void)snprintf(faultStr, sizeof(faultStr), "none");
    }

    aName  = (thermal.AState < 4U)       ? Shell_AStateName[thermal.AState]        : "?";
    thName = (thermal.ThermalState < 4U) ? Shell_ThermalName[thermal.ThermalState] : "?";

    (void)snprintf(Out, Size, "[%5lu.%lus] temp %s duty %u%% a_state %s thermal %s flags 0x%02X fault %s",
                   (unsigned long)(now / 1000U), (unsigned long)((now % 1000U) / 100U),
                   tempStr, (unsigned)thermal.DutyTargetPct, aName, thName,
                   (unsigned)thermal.FaultFlags, faultStr);
}

/* ======================= commands ======================= */

static void Shell_Ok(const char *Str)
{
    Shell_Puts("OK ");
    Shell_Puts(Str);
    Shell_Puts("\r\n");
}

static void Shell_Err(const char *Str)
{
    Cdd_DbgShell_Dbg.Errors++;
    Shell_Puts("ERR ");
    Shell_Puts(Str);
    Shell_Puts("\r\n");
}

static void Shell_CmdHelp(void)
{
    Shell_Puts("help                 this list\r\n"
               "status               temperature, duty, states, fault_flags, fault injection\r\n"
               "watch on|off         status line every second\r\n"
               "fault noresp         sensor gives no value\r\n"
               "fault fixed <degC>   sensor gives a set value (-100.0..200.0)\r\n"
               "fault stuck          value frozen at the last real one\r\n"
               "fault stop           end the injection (it also ends by itself)\r\n");
}

static void Shell_StartFault(Cdd_FaultInj_FaultType Fault, int16_t Deci, const char *Name)
{
    char                    msg[40];
    Cdd_FaultInj_StatusType fi;

    if (Cdd_FaultInj_Start(Fault, Deci) != E_OK) {
        Shell_Err("fault injection disabled in this build");
        return;
    }
    Cdd_FaultInj_GetStatus(&fi);
    (void)snprintf(msg, sizeof(msg), "%s, auto stop %lus", Name, (unsigned long)(fi.RemainingMs / 1000U));
    Shell_Ok(msg);
}

static void Shell_CmdFault(const char *Arg1, const char *Arg2)
{
    int32_t deci = 0;
    char    name[24];
    char    val[16];

    if ((Arg1 == NULL) || (Arg1[0] == '\0')) {
        Shell_Err("usage: fault noresp | fixed <degC> | stuck | stop");
    } else if (strcmp(Arg1, "noresp") == 0) {
        Shell_StartFault(CDD_FAULTINJ_TEMP_NO_RESPONSE, 0, "noresp");
    } else if (strcmp(Arg1, "fixed") == 0) {
        if ((Arg2 == NULL) || !Shell_ParseDeci(Arg2, &deci) ||
            (deci < CDD_DBGSHELL_FIXED_MIN_DECI) || (deci > CDD_DBGSHELL_FIXED_MAX_DECI)) {
            Shell_Err("usage: fault fixed <degC>, -100.0..200.0, one decimal");
        } else {
            Shell_FormatDeci(deci, val, sizeof(val));
            (void)snprintf(name, sizeof(name), "fixed %sC", val);
            Shell_StartFault(CDD_FAULTINJ_TEMP_FIXED, (int16_t)deci, name);
        }
    } else if (strcmp(Arg1, "stuck") == 0) {
        Shell_StartFault(CDD_FAULTINJ_TEMP_STUCK, 0, "stuck");
    } else if (strcmp(Arg1, "stop") == 0) {
        Shell_Ok(Cdd_FaultInj_IsActive() ? "stop" : "stop (no injection)");
        Cdd_FaultInj_Stop();
    } else {
        Shell_Err("usage: fault noresp | fixed <degC> | stuck | stop");
    }
}

static void Shell_Execute(char *Line)
{
    char   *tok[SHELL_MAX_TOKENS] = { NULL, NULL, NULL };
    uint8_t n = 0U;
    char   *p;

    for (p = Line; *p != '\0'; p++) {               /* commands are case-insensitive */
        if ((*p >= 'A') && (*p <= 'Z')) {
            *p = (char)(*p - 'A' + 'a');
        }
    }
    p = Line;                                        /* split on spaces, at most 3 words */
    while ((*p != '\0') && (n < SHELL_MAX_TOKENS)) {
        while (*p == ' ') {
            *p++ = '\0';
        }
        if (*p == '\0') {
            break;
        }
        tok[n++] = p;
        while ((*p != ' ') && (*p != '\0')) {
            p++;
        }
    }
    if (n == 0U) {
        return;                                      /* empty line: just a new prompt */
    }
    Cdd_DbgShell_Dbg.Commands++;

    if (strcmp(tok[0], "help") == 0) {
        Shell_CmdHelp();
    } else if (strcmp(tok[0], "status") == 0) {
        Shell_FormatStatus(Shell_StatusBuf, sizeof(Shell_StatusBuf));
        Shell_Puts(Shell_StatusBuf);
        Shell_Puts("\r\n");
    } else if ((strcmp(tok[0], "watch") == 0) && (tok[1] != NULL) && (strcmp(tok[1], "on") == 0)) {
        Shell_WatchOn = true;
        (void)GetCounterValue(OsCounter_SysTick, &Shell_WatchLastTick);
        Shell_Ok("watch on");
    } else if ((strcmp(tok[0], "watch") == 0) && (tok[1] != NULL) && (strcmp(tok[1], "off") == 0)) {
        Shell_WatchOn = false;
        Shell_Ok("watch off");
    } else if (strcmp(tok[0], "watch") == 0) {
        Shell_Err("usage: watch on | watch off");
    } else if (strcmp(tok[0], "fault") == 0) {
        Shell_CmdFault(tok[1], tok[2]);
    } else {
        Shell_Err("unknown command, type 'help'");
    }
}

/* ======================= input ======================= */

static void Shell_Enter(void)
{
    Shell_Puts("\r\n");
    Shell_Line[Shell_LineLen] = '\0';
    Shell_Execute(Shell_Line);
    Shell_LineLen = 0U;
    Shell_Prompt();
}

static void Shell_HandleChar(uint8_t c)
{
    if (c == (uint8_t)'\r') {
        Shell_LastWasCr = true;
        Shell_Enter();
        return;
    }
    if (c == (uint8_t)'\n') {
        if (!Shell_LastWasCr) {
            Shell_Enter();
        }
        Shell_LastWasCr = false;
        return;
    }
    Shell_LastWasCr = false;

    if ((c == ASCII_BS) || (c == ASCII_DEL)) {
        if (Shell_LineLen > 0U) {
            Shell_LineLen--;
            Shell_Puts("\b \b");
        }
    } else if (c == ASCII_ETX) {
        Shell_LineLen = 0U;
        Shell_Puts("^C\r\n");
        Shell_Prompt();
    } else if ((c >= 0x20U) && (c < 0x7FU)) {
        if (Shell_LineLen < CDD_DBGSHELL_LINE_MAX) {
            Shell_Line[Shell_LineLen++] = (char)c;
            Shell_Put((const char *)&c, 1U);        /* echo */
        }
    } else {
        /* other control bytes (arrow keys etc.) are ignored */
    }
}

static void Shell_ReadRx(void)
{
    /* CNDTR counts down from the size and reloads (circular): bytes written = size - CNDTR */
    uint16_t pos = (uint16_t)(CDD_DBGSHELL_RX_BUF_SIZE - __HAL_DMA_GET_COUNTER(huart2.hdmarx));

    if (pos >= CDD_DBGSHELL_RX_BUF_SIZE) {
        pos = 0U;
    }
    while (Shell_RxTail != pos) {
        Shell_HandleChar(Shell_RxBuf[Shell_RxTail]);
        Shell_RxTail = (uint16_t)((Shell_RxTail + 1U) % CDD_DBGSHELL_RX_BUF_SIZE);
        Cdd_DbgShell_Dbg.RxBytes++;
    }
}

/* ======================= API ======================= */

void Cdd_DbgShell_Init(void)
{
    Shell_RxTail  = 0U;
    Shell_RxReady = false;
    Shell_Puts("\r\nAIDE board A shell. type 'help'\r\n");

    /* Without the .ioc DMA setting the board must still run, only without input */
    if ((huart2.hdmarx == NULL) || (huart2.hdmarx->Init.Mode != DMA_CIRCULAR)) {
        Shell_Puts("shell: USART2_RX DMA (circular) not configured, input disabled\r\n");
    } else if (HAL_UART_Receive_DMA(&huart2, Shell_RxBuf, CDD_DBGSHELL_RX_BUF_SIZE) == HAL_OK) {
        Shell_RxReady = true;
    } else {
        Shell_Puts("shell: RX DMA start failed, input disabled\r\n");
    }
    Shell_Prompt();
}

void Cdd_DbgShell_MainFunction(void)
{
    Cdd_FaultInj_StatusType fi;
    TickType                now = 0U;

    if (Shell_RxReady) {
        Shell_ReadRx();
    }

    Cdd_FaultInj_GetStatus(&fi);
    if (fi.TimeoutCount != Shell_LastTimeoutCount) {
        Shell_LastTimeoutCount = fi.TimeoutCount;
        Shell_PrintAsync("fault timeout: injection ended by itself");
    }

    if (Shell_WatchOn) {
        (void)GetCounterValue(OsCounter_SysTick, &now);
        if ((TickType)(now - Shell_WatchLastTick) >= CDD_DBGSHELL_WATCH_PERIOD_MS) {
            Shell_WatchLastTick = now;      /* a late call shifts the grid instead of bursting */
            Shell_FormatStatus(Shell_StatusBuf, sizeof(Shell_StatusBuf));
            Shell_PrintAsync(Shell_StatusBuf);
        }
    }

    Shell_Flush();
}
