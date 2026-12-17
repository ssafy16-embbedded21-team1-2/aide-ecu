#ifndef CDD_BMP280_CFG_H
#define CDD_BMP280_CFG_H

/* 7-bit I2C address. CSB and SDO are not connected on the module -> 0x76 (HW check 2026-11-06) */
#define CDD_BMP280_I2C_ADDR_7BIT        (0x76U)

/*
 * Timeout for one I2C transfer [ms], passed to HAL.
 * Longest transfer is a 2-byte read: (3 + 2) bytes x 9 bit at 100 kHz = 0.45 ms (calc).
 * HAL fails when (now - start) > timeout, so with a 1 ms tick the real limit is 2..3 ms.
 * Note: HAL also waits up to 25 ms for the BUSY flag before every transfer (fixed inside HAL).
 */
#define CDD_BMP280_I2C_TIMEOUT_MS       (2U)
#define CDD_BMP280_BUSY_TIMEOUT_MS      (1U)

/* Consecutive failed MainFunction calls before a bus recovery (D-033): 3 x 100 ms = 300 ms */
#define CDD_BMP280_RECOVERY_FAIL_COUNT  (3U)

/*
 * I2C1 pins for the bus clear by bit-banging (D-013: remap PB8 = SCL, PB9 = SDA).
 * Must match board_a.ioc - CubeMX does not generate these names.
 */
#define CDD_BMP280_SCL_PORT             GPIOB
#define CDD_BMP280_SCL_PIN              GPIO_PIN_8
#define CDD_BMP280_SDA_PORT             GPIOB
#define CDD_BMP280_SDA_PIN              GPIO_PIN_9
#define CDD_BMP280_GPIO_CLK_ENABLE()    __HAL_RCC_GPIOB_CLK_ENABLE()

#endif /* CDD_BMP280_CFG_H */
