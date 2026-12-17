#ifndef DCM_CFG_H_
#define DCM_CFG_H_

/* Names needed to compile common/ComStack/Dcm.c. Board A has no diagnostics yet:
   nothing calls Dcm, so the linker drops it. */
#include "ComStack_Cfg.h"

#define DCM_TX_PDU            PDU_NUM_TX    /* not a valid PDU: CanIf_Transmit would reject it */
#define DCM_NUM_ITEMS         1u
#define DCM_TX_RETRY_TICKS    1u

#endif /* DCM_CFG_H_ */
