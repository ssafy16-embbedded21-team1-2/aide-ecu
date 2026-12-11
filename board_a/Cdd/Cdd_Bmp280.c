#include <stddef.h>
#include "Cdd_Bmp280.h"
#include "Cdd_Bmp280_Cfg.h"
#include "i2c.h"        /* hi2c1, MX_I2C1_Init: CubeMX code, called here instead of main() (D-021) */

/* ---- BMP280 registers (BMP280 datasheet register map, check needed) ---- */
#define BMP280_REG_CALIB_T1         (0x88U)     /* dig_T1 uint16, little-endian register pair */
#define BMP280_REG_CALIB_T2         (0x8AU)     /* dig_T2 int16 */
#define BMP280_REG_CALIB_T3         (0x8CU)     /* dig_T3 int16 */
#define BMP280_REG_CHIP_ID          (0xD0U)
#define BMP280_REG_CTRL_MEAS        (0xF4U)
#define BMP280_REG_CONFIG           (0xF5U)
#define BMP280_REG_TEMP_MSB         (0xFAU)     /* temp_msb, temp_lsb (, temp_xlsb) */

#define BMP280_CHIP_ID_VALUE        (0x58U)
#define BMP280_TEMP_READ_LEN        (2U)        /* msb + lsb only, see Cdd_Bmp280_ReadTemperature */

/* ctrl_meas = osrs_t[7:5] | osrs_p[4:2] | mode[1:0] */
#define BMP280_OSRS_T_X1            (0x1U << 5)
#define BMP280_OSRS_P_SKIPPED       (0x0U << 2)     /* pressure is not used anywhere */
#define BMP280_MODE_NORMAL          (0x3U)
#define BMP280_CTRL_MEAS_VALUE      (BMP280_OSRS_T_X1 | BMP280_OSRS_P_SKIPPED | BMP280_MODE_NORMAL) /* 0x23 */

/* config = t_sb[7:5] | filter[4:2] | spi3w_en[0]: standby 0.5 ms, IIR filter off (= reset value) */
#define BMP280_CONFIG_VALUE         (0x00U)

/* The 2-byte temperature read is only lossless with osrs_t x1 and the IIR filter off (16-bit result) */
_Static_assert((BMP280_CTRL_MEAS_VALUE >> 5) == 1U, "2-byte temperature read needs osrs_t x1");
_Static_assert(((BMP280_CONFIG_VALUE >> 2) & 0x7U) == 0U, "2-byte temperature read needs IIR filter off");

/* Raw adc_T in the data registers after a sensor reset (no conversion yet) */
#define BMP280_ADC_T_RESET_VALUE    (0x80000L)

typedef enum
{
    CDD_BMP280_STATE_NOT_READY = 0,     /* sensor not set up: boot, or it lost its setup */
    CDD_BMP280_STATE_READY              /* set up: periodic reads allowed */
} Cdd_Bmp280_StateType;

typedef enum
{
    CDD_BMP280_READ_OK = 0,
    CDD_BMP280_READ_COMM_FAIL,          /* an I2C transfer failed */
    CDD_BMP280_READ_SENSOR_RESET        /* sensor answers but lost its setup (sleep mode, reset values) */
} Cdd_Bmp280_ReadResultType;

typedef struct
{
    uint16_t T1;
    int16_t  T2;
    int16_t  T3;
} Cdd_Bmp280_CalibType;

static Cdd_Bmp280_StateType Cdd_Bmp280_State      = CDD_BMP280_STATE_NOT_READY;
static Cdd_Bmp280_CalibType Cdd_Bmp280_Calib;
static int32_t              Cdd_Bmp280_TempCentiDegC;           /* last valid value [0.01 degC] */
static Std_ReturnType       Cdd_Bmp280_TempStatus = E_NOT_OK;   /* E_OK: the last read gave a value */

/* Debugger-only counters (Live Expressions). volatile keeps the stores at -Os. */
static volatile struct
{
    uint32_t ReadOk;
    uint32_t ReadFail;
    uint32_t Setup;             /* successful sensor setups: 1 after boot */
    uint32_t LastHalError;      /* HAL_I2C_GetError() of the last failed transfer */
    uint32_t BusyTimeout;       /* transfers not started: bus still busy after CDD_BMP280_BUSY_TIMEOUT_MS */
} Cdd_Bmp280_Dbg;

static uint8_t              Cdd_Bmp280_BusLocked = 0U;

/* ---- I2C access (blocking HAL, 8-bit register address) ---- */

static Std_ReturnType Cdd_Bmp280_WaitBusFree(void)
{
    const uint32_t start = HAL_GetTick();       /* TIM4 HAL tick [ms], same clock as HAL timeouts */

    for (;;) {
        if (__HAL_I2C_GET_FLAG(&hi2c1, I2C_FLAG_BUSY) == RESET) {
            return E_OK;
        }
        if ((HAL_GetTick() - start) > CDD_BMP280_BUSY_TIMEOUT_MS) {
            Cdd_Bmp280_BusLocked = 1U;
            Cdd_Bmp280_Dbg.BusyTimeout++;
            return E_NOT_OK;
        }
    }
}

/*
 * START, addr+W, Reg, repeated START, addr+R, Len bytes, STOP.
 * Keep Len <= 2: for 3 or more bytes the F1 HAL disables all interrupts and waits for BTF
 * ("3 Last bytes" in HAL_I2C_Mem_Read) - normally one byte time, up to its 35 ms loop if the bus dies there.
 */
static Std_ReturnType Cdd_Bmp280_ReadRegs(uint8_t Reg, uint8_t *Data, uint16_t Len)
{
    Std_ReturnType status = E_OK;

    if (Cdd_Bmp280_WaitBusFree() != E_OK) {
        return E_NOT_OK;                    /* HAL not called, LastHalError left as it was */
    }

    if (HAL_I2C_Mem_Read(&hi2c1, (uint16_t)(CDD_BMP280_I2C_ADDR_7BIT << 1), Reg, I2C_MEMADD_SIZE_8BIT,
                         Data, Len, CDD_BMP280_I2C_TIMEOUT_MS) != HAL_OK) {
        Cdd_Bmp280_Dbg.LastHalError = HAL_I2C_GetError(&hi2c1);
        status = E_NOT_OK;
    }
    return status;
}

/* START, addr+W, Reg, Value, STOP */
static Std_ReturnType Cdd_Bmp280_WriteReg(uint8_t Reg, uint8_t Value)
{
    Std_ReturnType status = E_OK;

    if (Cdd_Bmp280_WaitBusFree() != E_OK) {
        return E_NOT_OK;                    /* HAL not called, LastHalError left as it was */
    }

    if (HAL_I2C_Mem_Write(&hi2c1, (uint16_t)(CDD_BMP280_I2C_ADDR_7BIT << 1), Reg, I2C_MEMADD_SIZE_8BIT,
                          &Value, 1U, CDD_BMP280_I2C_TIMEOUT_MS) != HAL_OK) {
        Cdd_Bmp280_Dbg.LastHalError = HAL_I2C_GetError(&hi2c1);
        status = E_NOT_OK;
    }
    return status;
}

/* Calibration words are little-endian register pairs (LSB at the lower address) */
static Std_ReturnType Cdd_Bmp280_ReadWordLe(uint8_t Reg, uint16_t *Value)
{
    uint8_t        b[2];
    Std_ReturnType status = Cdd_Bmp280_ReadRegs(Reg, b, 2U);

    if (status == E_OK) {
        *Value = (uint16_t)(((uint16_t)b[1] << 8) | b[0]);
    }
    return status;
}

/* ---- Device ---- */

/* Chip id -> calibration -> config -> ctrl_meas (normal mode). Same path at boot and after a sensor reset. */
static Std_ReturnType Cdd_Bmp280_SetupSensor(void)
{
    uint8_t  id = 0U;
    uint16_t t1 = 0U;
    uint16_t t2 = 0U;
    uint16_t t3 = 0U;

    if ((Cdd_Bmp280_ReadRegs(BMP280_REG_CHIP_ID, &id, 1U) != E_OK) || (id != BMP280_CHIP_ID_VALUE)) {
        return E_NOT_OK;
    }
    if ((Cdd_Bmp280_ReadWordLe(BMP280_REG_CALIB_T1, &t1) != E_OK) ||
        (Cdd_Bmp280_ReadWordLe(BMP280_REG_CALIB_T2, &t2) != E_OK) ||
        (Cdd_Bmp280_ReadWordLe(BMP280_REG_CALIB_T3, &t3) != E_OK)) {
        return E_NOT_OK;                    /* stored calibration is left as it was */
    }
    Cdd_Bmp280_Calib.T1 = t1;
    Cdd_Bmp280_Calib.T2 = (int16_t)t2;
    Cdd_Bmp280_Calib.T3 = (int16_t)t3;

    /* config before ctrl_meas: writes to config in normal mode may be ignored (datasheet) */
    if (Cdd_Bmp280_WriteReg(BMP280_REG_CONFIG, BMP280_CONFIG_VALUE) != E_OK) {
        return E_NOT_OK;
    }
    return Cdd_Bmp280_WriteReg(BMP280_REG_CTRL_MEAS, BMP280_CTRL_MEAS_VALUE);
}

/*
 * Bosch integer compensation (BMP280 datasheet, 32-bit fixed-point version):
 * adc_T (20 bit) -> temperature [0.01 degC]. Same steps as the datasheet, but the products
 * are done in 64 bit: at the ends of the 20-bit range the 32-bit products reach 94 % of
 * INT32_MAX even with the datasheet example calibration (calc), so a corrupted raw value
 * (I2C has no CRC) could overflow, which is undefined behaviour for signed int in C.
 * Right shift of a negative value: GCC shifts arithmetically, as the datasheet code assumes.
 */
static int32_t Cdd_Bmp280_CompensateT(int32_t AdcT)
{
    const int64_t t1    = (int64_t)Cdd_Bmp280_Calib.T1;
    const int64_t t2    = (int64_t)Cdd_Bmp280_Calib.T2;
    const int64_t t3    = (int64_t)Cdd_Bmp280_Calib.T3;
    const int64_t d1    = (int64_t)(AdcT >> 3) - (t1 << 1);
    const int64_t d2    = (int64_t)(AdcT >> 4) - t1;
    const int64_t var1  = (d1 * t2) >> 11;
    const int64_t var2  = (((d2 * d2) >> 12) * t3) >> 14;
    const int64_t tFine = var1 + var2;

    return (int32_t)(((tFine * 5) + 128) >> 8);
}

static Cdd_Bmp280_ReadResultType Cdd_Bmp280_ReadTemperature(void)
{
    uint8_t raw[BMP280_TEMP_READ_LEN];
    uint8_t ctrlMeas = 0U;
    int32_t adcT;

    /* One burst read (the sensor keeps both bytes from the same conversion). Two bytes are enough:
       with osrs_t x1 and the filter off the result has 16-bit resolution, temp_xlsb carries no data. */
    if (Cdd_Bmp280_ReadRegs(BMP280_REG_TEMP_MSB, raw, BMP280_TEMP_READ_LEN) != E_OK) {
        return CDD_BMP280_READ_COMM_FAIL;
    }

    /* 20-bit raw value: msb -> [19:12], lsb -> [11:4], [3:0] = 0 */
    adcT = ((int32_t)raw[0] << 12) | ((int32_t)raw[1] << 4);

    if (adcT == BMP280_ADC_T_RESET_VALUE) {
        /* The reset value is also a possible real reading (about 26 degC with the datasheet
           example calibration). Trust it only if the sensor still has our ctrl_meas:
           a power-on reset puts it back in sleep mode (ctrl_meas = 0). */
        if (Cdd_Bmp280_ReadRegs(BMP280_REG_CTRL_MEAS, &ctrlMeas, 1U) != E_OK) {
            return CDD_BMP280_READ_COMM_FAIL;
        }
        if (ctrlMeas != BMP280_CTRL_MEAS_VALUE) {
            return CDD_BMP280_READ_SENSOR_RESET;
        }
    }

    Cdd_Bmp280_TempCentiDegC = Cdd_Bmp280_CompensateT(adcT);
    return CDD_BMP280_READ_OK;
}

/* ---- API ---- */

void Cdd_Bmp280_Init(void)
{
    MX_I2C1_Init();                     /* registers + MSP (PB8/PB9 AF open-drain, I2C1 remap), no bus traffic */
    Cdd_Bmp280_State      = CDD_BMP280_STATE_NOT_READY;
    Cdd_Bmp280_TempStatus = E_NOT_OK;
}

void Cdd_Bmp280_MainFunction(void)
{
    Cdd_Bmp280_ReadResultType result;
    Cdd_Bmp280_BusLocked = 0U;              /* per call: set again by WaitBusFree if the bus is locked */

    if (Cdd_Bmp280_State == CDD_BMP280_STATE_NOT_READY) {
        /* Setup only, no read in this call: the first conversion needs a few ms after setup,
           so the first read comes one period later. */
        Cdd_Bmp280_TempStatus = E_NOT_OK;
        if (Cdd_Bmp280_SetupSensor() == E_OK) {
            Cdd_Bmp280_State = CDD_BMP280_STATE_READY;
            Cdd_Bmp280_Dbg.Setup++;
        }
    } else {
        result = Cdd_Bmp280_ReadTemperature();
        if (result == CDD_BMP280_READ_OK) {
            Cdd_Bmp280_TempStatus = E_OK;
            Cdd_Bmp280_Dbg.ReadOk++;
        } else {
            Cdd_Bmp280_TempStatus = E_NOT_OK;
            Cdd_Bmp280_Dbg.ReadFail++;
            if (result == CDD_BMP280_READ_SENSOR_RESET) {
                Cdd_Bmp280_State = CDD_BMP280_STATE_NOT_READY;      /* set it up again next call */
            }
            /* COMM_FAIL: simply retried next period here. Failure count and bus recovery: piece 2 */
        }
    }
}

Std_ReturnType Cdd_Bmp280_GetTemperature(int32_t *TempCentiDegC)
{
    Std_ReturnType status = E_NOT_OK;

    if ((TempCentiDegC != NULL) && (Cdd_Bmp280_TempStatus == E_OK)) {
        *TempCentiDegC = Cdd_Bmp280_TempCentiDegC;
        status = E_OK;
    }
    return status;
}
