#ifndef COMSTACK_CFG_H_
#define COMSTACK_CFG_H_

/* PDU numbers of board A. CanIf, PduR and Com use the same number (1:1). IDs: CanIf_Cfg.c */

/* Received PDUs */
#define PduConf_RxPdu_B_FAN_STATUS       ((PduIdType)0u)   /* 0x340, 100 ms */
#define PDU_NUM_RX                       1u

/* Transmitted PDUs. Com sends them in this order, every Com_MainFunctionTx period */
#define PduConf_TxPdu_A_FAN_CMD          ((PduIdType)0u)   /* 0x100, 100 ms */
#define PduConf_TxPdu_A_THERMAL_STATUS   ((PduIdType)1u)   /* 0x300, 100 ms */
#define PDU_NUM_TX                       2u

/* PDUR_DCM_RX_PDU / PDUR_DCM_TX_PDU are not defined: board A has no diagnostics yet, all PDUs go to Com */

/* Every message has DLC 8 */
#define COMSTACK_PDU_LENGTH              8u

#endif /* COMSTACK_CFG_H_ */
