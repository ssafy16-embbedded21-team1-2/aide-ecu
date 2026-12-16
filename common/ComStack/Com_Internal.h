/*
 * Com_Internal.h
 *
 *  신호 표 타입. Com.c와 Config/Com_Cfg.c만 include.
 */

#ifndef COM_INTERNAL_H_
#define COM_INTERNAL_H_

#include "Com.h"

typedef enum {
    COM_DIR_RX = 0u,
    COM_DIR_TX
} Com_DirectionType;

typedef struct {
    Com_DirectionType dir;
    PduIdType         pdu;        /* 받는/보내는 PDU 번호 */
    uint8_t           startByte;  /* 시작 바이트 */
    uint8_t           length;     /* 1 = uint8, 2 = uint16 리틀 엔디안 */
} Com_SignalConfigType;

extern const Com_SignalConfigType Com_SignalCfg[COM_NUM_SIGNALS];

#endif /* COM_INTERNAL_H_ */
