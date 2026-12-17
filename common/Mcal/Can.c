/*
 * Can.c
 *
 *  Created on: Dec 9, 2026
 *      Author: SSAFY
 */


#include <stddef.h>
#include "Can_Internal.h"
#include "CanIf_Cbk.h"

#define CAN_FILTER_BANKS        14u    /* F103 bxCAN 필터 뱅크 수 */
#define CAN_FILTER_STDID_SHIFT  21u    /* 32비트 필터에서 표준 ID 위치 */
#define CAN_STDID_MASK          0x7FFu /* 표준 ID 11비트 */
#define CAN_HW_TIMEOUT   0xFFFFu   /* 모드 전환을 기다리는 최대 반복 횟수 */

#define CAN_TX_MAILBOXES   3u
#define CAN_MAX_DLC        8u

#define CAN_RX_FIFO_DEPTH   3u

/* MCR에서 설정 표가 정하는 옵션 비트들 (INRQ, SLEEP, DBF는 제외) */
#define CAN_MCR_OPTION_MASK  (CAN_MCR_TTCM | CAN_MCR_ABOM | CAN_MCR_AWUM | \
                              CAN_MCR_NART | CAN_MCR_RFLM | CAN_MCR_TXFP)

static uint8_t Can_HwTimeoutFlag = 0u;   /* 1 = 하드웨어가 응답하지 않음 (디버깅용) */

/* 메일박스마다 어떤 PDU를 보냈는지 기억 → 5-3 송신 완료 알림에 사용 */
static PduIdType Can_TxPduHandle[CAN_TX_MAILBOXES];

static Can_ErrorStatusType Can_ErrStatus;   /* 0으로 시작 = ACTIVE, 카운트 0 */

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
        /*버스오프를 MSR.ERRI에 기록만 (ERRIE = 0 → 인터럽트 없음) */
        CAN1->IER = CAN_IER_BOFIE;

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

/* 메일박스 하나의 송신 완료(RQCP)를 처리하고, 성공(TXOK)이면 CanIf에 알린다.
 * 같은 메일박스에 다시 TXRQ를 쓰면 하드웨어가 그 메일박스의 RQCP·TXOK를 지우므로(RM0008),
 * 완료를 확인하기 전에 재사용하면 송신 완료 알림이 사라진다 → Can_Write에서도 재사용 전에 부른다. */
static void Can_ConfirmMailbox(uint32_t mb, uint32_t tsr)
{
    uint32_t rqcp = CAN_TSR_RQCP0 << (mb * 8u);
    uint32_t txok = CAN_TSR_TXOK0 << (mb * 8u);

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

Can_ReturnType Can_Write(Can_HwHandleType Hth, const Can_PduType *PduInfo)
{
    uint32_t mb;
    uint32_t k;
    uint32_t tsr;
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

    /* 2. 빈 메일박스 찾기: 완료 처리가 끝난 메일박스(TME = 1, RQCP = 0)를 먼저 고른다 */
    tsr = CAN1->TSR;
    if ((tsr & CAN_TSR_TME) == 0u)
    {
        return CAN_BUSY;              /* 3개 모두 송신 대기 중 */
    }
    mb = CAN_TX_MAILBOXES;
    for (k = 0u; k < CAN_TX_MAILBOXES; k++)
    {
        if (((tsr & (CAN_TSR_TME0 << k)) != 0u) && ((tsr & (CAN_TSR_RQCP0 << (k * 8u))) == 0u))
        {
            mb = k;
            break;
        }
    }
    if (mb == CAN_TX_MAILBOXES)
    {
        /* 빈 메일박스가 모두 완료 처리 전 → 하나를 골라 완료를 먼저 알리고 재사용 */
        mb = (tsr & CAN_TSR_CODE) >> CAN_TSR_CODE_Pos;
        Can_ConfirmMailbox(mb, tsr);
    }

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

    tsr = CAN1->TSR;    /* 한 번만 읽어서 세 메일박스를 같은 시점 기준으로 판단 */

    for (mb = 0u; mb < CAN_TX_MAILBOXES; mb++)
    {
        Can_ConfirmMailbox(mb, tsr);
    }
}

void Can_MainFunction_Read(void)
{
    uint8_t   count;
    uint32_t  rir;
    uint32_t  rdtr;
    uint32_t  rdlr;
    uint32_t  rdhr;
    uint8_t   dlc;
    uint8_t   data[CAN_MAX_DLC];
    uint32_t  timeout;

    /* 오버런: FIFO가 꽉 찬 상태에서 프레임이 더 와서 잃어버림 */
    if ((CAN1->RF0R & CAN_RF0R_FOVR0) != 0u)
    {
        CAN1->RF0R = CAN_RF0R_FOVR0;          /* FOVR0만 1을 써서 지움 */
        Can_ErrStatus.rxOverrunCount++;
    }

    /* FIFO 깊이(3)만큼만 → 프레임이 계속 들어와도 이 함수가 끝나지 않는 일 방지 */
    for (count = 0u; count < CAN_RX_FIFO_DEPTH; count++)
    {
        if ((CAN1->RF0R & CAN_RF0R_FMP0) == 0u)
        {
            break;                         /* FIFO 비었음 */
        }

        /* 1. 출력 메일박스를 지역 변수로 복사 */
        rir  = CAN1->sFIFOMailBox[0].RIR;
        rdtr = CAN1->sFIFOMailBox[0].RDTR;
        rdlr = CAN1->sFIFOMailBox[0].RDLR;
        rdhr = CAN1->sFIFOMailBox[0].RDHR;

        /* 2. FIFO 자리 비우기 (RFOM0만 1로 씀) → 하드웨어가 처리하면 RFOM0이 0으로 돌아옴 */
        CAN1->RF0R = CAN_RF0R_RFOM0;
        timeout = CAN_HW_TIMEOUT;
        while (((CAN1->RF0R & CAN_RF0R_RFOM0) != 0u) && (timeout > 0u))
        {
            timeout--;
        }

        /* 3. 표준 ID 데이터 프레임만 위층으로 */
        if (((rir & CAN_RI0R_IDE) != 0u) || ((rir & CAN_RI0R_RTR) != 0u))
        {
            continue;
        }

        dlc = (uint8_t)(rdtr & CAN_RDT0R_DLC);
        if (dlc > CAN_MAX_DLC)
        {
            dlc = CAN_MAX_DLC;             /* DLC 9~15는 데이터 8바이트 (CAN 2.0 규칙) */
        }

        data[0] = (uint8_t)(rdlr);       data[1] = (uint8_t)(rdlr >> 8);
        data[2] = (uint8_t)(rdlr >> 16); data[3] = (uint8_t)(rdlr >> 24);
        data[4] = (uint8_t)(rdhr);       data[5] = (uint8_t)(rdhr >> 8);
        data[6] = (uint8_t)(rdhr >> 16); data[7] = (uint8_t)(rdhr >> 24);

        CanIf_RxIndication(CanConf_CanHardwareObject_Rx,
                           (Can_IdType)((rir >> CAN_RI0R_STID_Pos) & CAN_STDID_MASK),
                           dlc, data);
    }
}

void Can_MainFunction_BusOff(void)
{
    uint32_t esr;
    uint8_t  lec;

    /* 1. 버스오프 기록 (6-2) */
    if ((CAN1->MSR & CAN_MSR_ERRI) != 0u)
    {
        CAN1->MSR = CAN_MSR_ERRI;
        Can_ErrStatus.busOffCount++;
        CanIf_ControllerBusOff(CanConf_CanController_0);
    }

    /* 2. 에러 상태 읽기 */
    esr = CAN1->ESR;
    Can_ErrStatus.tec = (uint8_t)((esr & CAN_ESR_TEC) >> CAN_ESR_TEC_Pos);
    Can_ErrStatus.rec = (uint8_t)((esr & CAN_ESR_REC) >> CAN_ESR_REC_Pos);

    if ((esr & CAN_ESR_BOFF) != 0u)      { Can_ErrStatus.state = CAN_ERRSTATE_BUSOFF;  }
    else if ((esr & CAN_ESR_EPVF) != 0u) { Can_ErrStatus.state = CAN_ERRSTATE_PASSIVE; }
    else if ((esr & CAN_ESR_EWGF) != 0u) { Can_ErrStatus.state = CAN_ERRSTATE_WARNING; }
    else                                 { Can_ErrStatus.state = CAN_ERRSTATE_ACTIVE;  }

    /* 3. 새 에러 종류: 0(없음)·7(우리가 써 둔 표시)이 아니면 새로 난 에러 */
    lec = (uint8_t)((esr & CAN_ESR_LEC) >> CAN_ESR_LEC_Pos);
    if ((lec != 0u) && (lec != 7u))
    {
        Can_ErrStatus.lastErrorCode = lec;
        CAN1->ESR = CAN_ESR_LEC;           /* LEC = 7로 표시 → 다음에 바뀌면 새 에러 */
    }
}

Std_ReturnType Can_GetErrorStatus(uint8_t Controller, Can_ErrorStatusType *Status)
{
    if ((Controller != CanConf_CanController_0) || (Status == NULL))
    {
        return E_NOT_OK;
    }
    *Status = Can_ErrStatus;               /* 복사본을 넘김 → 위층이 원본을 못 바꿈 */
    return E_OK;
}
