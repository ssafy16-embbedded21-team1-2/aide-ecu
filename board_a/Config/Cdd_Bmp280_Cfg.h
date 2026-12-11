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

#endif /* CDD_BMP280_CFG_H */
