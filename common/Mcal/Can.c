/*
 * Can.c
 *
 *  Created on: Dec 9, 2026
 *      Author: SSAFY
 */


#include <stddef.h>
#include "Can_Internal.h"
#include <stddef.h>
#include "Can_Internal.h"
#include "CanIf_Cbk.h"

#define CAN_FILTER_BANKS        14u    /* F103 bxCAN 필터 뱅크 수 */
#define CAN_FILTER_STDID_SHIFT  21u    /* 32비트 필터에서 표준 ID 위치 */
#define CAN_STDID_MASK          0x7FFu /* 표준 ID 11비트 */
#define CAN_HW_TIMEOUT   0xFFFFu   /* 모드 전환을 기다리는 최대 반복 횟수 */

#define CAN_TX_MAILBOXES   3u
#define CAN_MAX_DLC        8u

/* MCR에서 설정 표가 정하는 옵션 비트들 (INRQ, SLEEP, DBF는 제외) */
#define CAN_MCR_OPTION_MASK  (CAN_MCR_TTCM | CAN_MCR_ABOM | CAN_MCR_AWUM | \
                              CAN_MCR_NART | CAN_MCR_RFLM | CAN_MCR_TXFP)

static uint8_t Can_HwTimeoutFlag = 0u;   /* 1 = 하드웨어가 응답하지 않음 (디버깅용) */

/* 메일박스마다 어떤 PDU를 보냈는지 기억 → 5-3 송신 완료 알림에 사용 */
static PduIdType Can_TxPduHandle[CAN_TX_MAILBOXES];


static void Can_SetupFilters(const Can_ConfigType *Config)
{
    uint8_t  bank;
    uint8_t  numBanks;
    uint8_t  idx;
    uint32_t bankMask = 0u;
    Can_IdType first;
    Can_IdType second;

    /* ID 2개당 뱅크 1개 (홀수면 올림) */
    numBanks = (uint8_t)((Config->numRxIds + 1u) / 2u);
    if (numBanks > CAN_FILTER_BANKS)
    {
        numBanks = CAN_FILTER_BANKS;
    }

    CAN1->FMR |= CAN_FMR_FINIT;    /* 필터 설정 시작 */
    CAN1->FA1R = 0u;               /* 모든 뱅크 끄고 시작 */

    for (bank = 0u; bank < numBanks; bank++)
    {
        idx    = (uint8_t)(bank * 2u);
        first  = Config->rxIds[idx];
        /* ID가 홀수 개면 마지막 뱅크의 두 번째 칸에 첫 번째 ID를 한 번 더 넣음 */
        second = ((idx + 1u) < Config->numRxIds) ? Config->rxIds[idx + 1u] : first;

        CAN1->sFilterRegister[bank].FR1 = ((uint32_t)first  & CAN_STDID_MASK) << CAN_FILTER_STDID_SHIFT;
        CAN1->sFilterRegister[bank].FR2 = ((uint32_t)second & CAN_STDID_MASK) << CAN_FILTER_STDID_SHIFT;

        bankMask |= (1uL << bank);
    }

    CAN1->FM1R  = bankMask;   /* 목록 모드 */
    CAN1->FS1R  = bankMask;   /* 32비트 */
    CAN1->FFA1R = 0u;         /* 전부 FIFO0 */
    CAN1->FA1R  = bankMask;   /* 쓰는 뱅크만 켜기 */

    CAN1->FMR &= ~CAN_FMR_FINIT;   /* 필터 설정 끝 → 수신 가능 */
}


void Can_Init(const Can_ConfigType *Config)
{
    volatile uint32_t dummy;
    uint32_t timeout;


    if (Config == NULL)
    {
        return;
    }

    /*CAN1 클럭 켜기 */
    RCC->APB1ENR |= RCC_APB1ENR_CAN1EN;
    dummy = RCC->APB1ENR;      /* 클럭이 실제로 켜질 때까지 한 번 읽어서 기다림 */
    (void)dummy;


    /*슬립 해제 + 초기화 모드 요청을 한 번에 */
    CAN1->MCR = (CAN1->MCR & ~CAN_MCR_SLEEP) | CAN_MCR_INRQ;

        /* 하드웨어가 "초기화 모드 들어옴(INAK=1), 슬립 아님(SLAK=0)"을 알릴 때까지 기다림 */
        timeout = CAN_HW_TIMEOUT;
        while ((((CAN1->MSR & CAN_MSR_INAK) == 0u) || ((CAN1->MSR & CAN_MSR_SLAK) != 0u))
               && (timeout > 0u))
        {
            timeout--;
        }

        if (timeout == 0u)
        {
            Can_HwTimeoutFlag = 1u;   /* 더 진행하지 않음 */
            return;
        }

        /*동작 옵션: 옵션 비트만 지우고 설정 표 값으로 채움 */
        CAN1->MCR = (CAN1->MCR & ~CAN_MCR_OPTION_MASK) | Config->mcr;

        /* 비트 타이밍 + 루프백: 레지스터 전체를 설정 표 값으로 */
        CAN1->BTR = Config->btr | ((Config->loopback != 0u) ? CAN_BTR_LBKM : 0u);

        /*수신 필터 */
        Can_SetupFilters(Config);

}

Can_ReturnType Can_SetControllerMode(uint8_t Controller, Can_StateTransitionType Transition)
{
    uint32_t timeout = CAN_HW_TIMEOUT;

    if (Controller != CanConf_CanController_0)
    {
        return CAN_NOT_OK;            /* F103RB에는 CAN1 하나뿐 */
    }

    switch (Transition)
    {
    case CAN_T_START:
        /* 초기화 모드 해제 요청 → 버스가 쉬는 걸(리세시브 11비트) 확인하면 INAK = 0 */
        CAN1->MCR &= ~CAN_MCR_INRQ;
        while (((CAN1->MSR & CAN_MSR_INAK) != 0u) && (timeout > 0u))
        {
            timeout--;
        }
        break;

    case CAN_T_STOP:
        /* 초기화 모드 진입 요청 → 송수신이 멈추면 INAK = 1 */
        CAN1->MCR |= CAN_MCR_INRQ;
        while (((CAN1->MSR & CAN_MSR_INAK) == 0u) && (timeout > 0u))
        {
            timeout--;
        }
        break;

    default:
        /* SLEEP / WAKEUP: 이 프로젝트에서는 쓰지 않음 */
        return CAN_NOT_OK;
    }

    if (timeout == 0u)
    {
        Can_HwTimeoutFlag = 1u;
        return CAN_NOT_OK;
    }

    return CAN_OK;
}

Can_ReturnType Can_Write(Can_HwHandleType Hth, const Can_PduType *PduInfo)
{
    uint32_t mb;
    uint8_t  data[CAN_MAX_DLC] = {0u};
    uint8_t  i;

    /* 1. 입력 검사 */
    if ((PduInfo == NULL) || (Hth != CanConf_CanHardwareObject_Tx))
    {
        return CAN_NOT_OK;
    }
    if ((PduInfo->length > CAN_MAX_DLC) ||
        ((PduInfo->length > 0u) && (PduInfo->sdu == NULL)))
    {
        return CAN_NOT_OK;
    }

    /* 2. 빈 메일박스 찾기 */
    if ((CAN1->TSR & CAN_TSR_TME) == 0u)
    {
        return CAN_BUSY;              /* 3개 모두 송신 대기 중 */
    }
    mb = (CAN1->TSR & CAN_TSR_CODE) >> CAN_TSR_CODE_Pos;

    /* 3. 데이터 준비 (길이 밖은 0) */
    for (i = 0u; i < PduInfo->length; i++)
    {
        data[i] = PduInfo->sdu[i];
    }

    /* 4. 길이·데이터 먼저 쓰기 */
    CAN1->sTxMailBox[mb].TDTR = (uint32_t)PduInfo->length;
    CAN1->sTxMailBox[mb].TDLR = ((uint32_t)data[3] << 24) | ((uint32_t)data[2] << 16) |
                                ((uint32_t)data[1] << 8)  |  (uint32_t)data[0];
    CAN1->sTxMailBox[mb].TDHR = ((uint32_t)data[7] << 24) | ((uint32_t)data[6] << 16) |
                                ((uint32_t)data[5] << 8)  |  (uint32_t)data[4];

    Can_TxPduHandle[mb] = PduInfo->swPduHandle;

    /* 5. ID + 송신 요청(TXRQ)은 맨 마지막 */
    CAN1->sTxMailBox[mb].TIR = (((uint32_t)PduInfo->id & CAN_STDID_MASK) << CAN_TI0R_STID_Pos)
                               | CAN_TI0R_TXRQ;

    return CAN_OK;
}


void Can_MainFunction_Write(void)
{
    uint32_t mb;
    uint32_t tsr;
    uint32_t rqcp;
    uint32_t txok;

    tsr = CAN1->TSR;    /* 한 번만 읽어서 세 메일박스를 같은 시점 기준으로 판단 */

    for (mb = 0u; mb < CAN_TX_MAILBOXES; mb++)
    {
        rqcp = CAN_TSR_RQCP0 << (mb * 8u);
        txok = CAN_TSR_TXOK0 << (mb * 8u);

        if ((tsr & rqcp) != 0u)
        {
            /* RQCP에 1을 쓰면 RQCP·TXOK·ALST·TERR이 함께 지워짐 */
            CAN1->TSR = rqcp;

            if ((tsr & txok) != 0u)
            {
                CanIf_TxConfirmation(Can_TxPduHandle[mb]);
            }
            /* TXOK = 0 (실패): 지금은 알리지 않음 → 6단계 에러 처리에서 다룸 */
        }
    }
}
