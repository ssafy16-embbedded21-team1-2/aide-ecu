/*
 * FanDiag.h
 *
 *  Created on: Dec 17, 2026
 *      Author: SSAFY
 *
 *  보드 B 진단 항목 값 (Dcm이 부름). 값 정의는 2026-12-17 팀 합의.
 *
 *  0x01 IDENTITY_BOOT    B2~3 boot_counter = 0xFFFF (저장소 없음 = 지원 안 함)
 *                        B4   reset_reason_flags: bit0 POR · bit1 핀 · bit2 소프트웨어 · bit3 IWDG · bit4 WWDG · bit5 저전력
 *                        B5~6 fw_build_tag,  B7 capabilities (bit0~2 = 항목 0x01~0x03 지원)
 *  0x02 CAN_HEALTH       B2 tec · B3 rec · B4 lec_last · B5 tx_err_cnt_sat (255에서 멈춤)
 *                        B6~7 last_cmd_age_10ms (마지막 유효 A_FAN_CMD 뒤 10 ms 개수, 0xFFFF에서 멈춤)
 *                        result FAULT = 에러 패시브 또는 버스오프
 *  0x03 FAN_HW_SELFCHECK B2~3 target_rpm_or_duty = 적용 듀티 % · B4~5 measured_rpm
 *                        B6 hall_pulse_ok = 최근 500 ms 안에 펄스 있음 (rpm > 0)
 *                        B7 driver_enable = 듀티 > 0 (ULN2003에 enable 핀이 없어 출력 명령 여부)
 *                        result FAULT = NO_ROTATION 고장 중
 */

#ifndef FANDIAG_H_
#define FANDIAG_H_

#include "Std_Types.h"
#include "Dcm.h"

#define FANDIAG_FW_BUILD_TAG     1217u
#define FANDIAG_CAPABILITIES     0x07u
#define FANDIAG_BOOT_COUNTER_NA  0xFFFFu

void    FanDiag_Init(void);   /* 리셋 원인을 읽어 둠: 다른 초기화보다 먼저 */

uint8_t FanDiag_ReadIdentityBoot(uint8_t data[DCM_PAYLOAD_LENGTH]);
uint8_t FanDiag_ReadCanHealth(uint8_t data[DCM_PAYLOAD_LENGTH]);
uint8_t FanDiag_ReadFanSelfCheck(uint8_t data[DCM_PAYLOAD_LENGTH]);

#endif /* FANDIAG_H_ */
