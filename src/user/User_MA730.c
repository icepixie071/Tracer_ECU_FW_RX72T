/* MA730 protocol: MPS MA730 datasheet Rev.1.1 (2022-08-08), pp.11-19.
 * https://www.monolithicpower.cn/cn/documentview/productdocument/index/version/2/document_type/Datasheet/lang/en/sku/MA730GQ-Z/document_id/3563/
 * RX72T integration: existing Config_RSPI0 pin routing, BSP delay/clock APIs.
 * No changes to generated driver callbacks are required.
 */
#include "User_MA730.h"
#include <stddef.h>

#ifdef USER_MA730_HOST_TEST
/* Protocol-test transport only; never define this in the firmware project. */
extern user_ma730_status_t ma730_test_init(uint8_t ssl);
extern user_ma730_status_t ma730_test_transfer(uint16_t tx, uint16_t *rx);
extern void ma730_test_delay(uint32_t us);
#define ma730_hw_init ma730_test_init
#define ma730_hw_transfer ma730_test_transfer
#define ma730_delay ma730_test_delay
#else
#include "r_cg_macrodriver.h"
#include "Config_RSPI0.h"

#define MA730_SPI_HZ       (1000000UL)
#define MA730_POLL_LIMIT   (1000UL)
#define MA730_SPSR_ERRORS  (0x1DU) /* UDRF, PERF, MODF, OVRF */

static void ma730_delay(uint32_t us)
{
    (void)R_BSP_SoftwareDelay(us, BSP_DELAY_MICROSECS);
}

static user_ma730_status_t ma730_wait(uint8_t mask, uint8_t expected)
{
    uint32_t remaining = MA730_POLL_LIMIT;
    uint8_t status;
    do
    {
        status = RSPI0.SPSR.BYTE;
        if ((status & MA730_SPSR_ERRORS) != 0U)
        {
            return USER_MA730_ERROR_SPI;
        }
        if ((status & mask) == expected)
        {
            return USER_MA730_OK;
        }
        ma730_delay(1U);
        remaining--;
    } while (remaining != 0U);
    return USER_MA730_ERROR_TIMEOUT;
}

static user_ma730_status_t ma730_hw_init(uint8_t ssl)
{
    uint32_t divisor;
    volatile uint8_t dummy;
    if (MSTP(RSPI0) != 0U)
    {
        return USER_MA730_ERROR_NOT_INITIALIZED;
    }
    if (RSPI0.SPCR.BIT.SPE != 0U)
    {
        return USER_MA730_ERROR_BUSY;
    }
    divisor = (BSP_PCLKB_HZ + (2UL * MA730_SPI_HZ) - 1UL) / (2UL * MA730_SPI_HZ);
    if ((divisor == 0U) || (divisor > 256U))
    {
        return USER_MA730_ERROR_ARGUMENT;
    }
    R_Config_RSPI0_Stop();
    RSPI0.SPCR.BYTE = _08_RSPI_MASTER_MODE;
    RSPI0.SPCR2.BYTE = 0U;
    RSPI0.SSLP.BYTE = 0U;
    RSPI0.SPPCR.BYTE = 0U;
    RSPI0.SPBR = (uint8_t)(divisor - 1U);
    RSPI0.SPDCR.BYTE = _00_RSPI_ACCESS_WORD | _00_RSPI_FRAMES_1;
    RSPI0.SPDCR2.BYTE = _00_RSPI_BYTESWAP_DISABLED;
    RSPI0.SPSCR.BYTE = _00_RSPI_SEQUENCE_LENGTH_1;
    RSPI0.SPCKD.BYTE = 0U;
    RSPI0.SSLND.BYTE = 0U;
    RSPI0.SPND.BYTE = 0U;
    RSPI0.SPCMD0.WORD = _0001_RSPI_RSPCK_SAMPLING_EVEN |
        _0002_RSPI_RSPCK_POLARITY_HIGH | _0F00_RSPI_DATA_LENGTH_BITS_16 |
        (uint16_t)((uint16_t)ssl << 4);
    /* SSLKP=0: CS rises after EVERY 16-bit frame, including register commands.
     * Default clock/SSL delays are one SCLK (>=1 us at the selected rate).
     */
    dummy = RSPI0.SPSR.BYTE;
    RSPI0.SPSR.BYTE = 0xA0U; /* Clear latched error flags per generated driver. */
    (void)dummy;
    return USER_MA730_OK;
}

static user_ma730_status_t ma730_hw_transfer(uint16_t tx, uint16_t *rx)
{
    user_ma730_status_t result;
    uint16_t received = 0U;
    if (RSPI0.SPCR.BIT.SPE != 0U)
    {
        return USER_MA730_ERROR_BUSY;
    }
    RSPI0.SPCR.BIT.SPE = 1U;
    result = ma730_wait(0x20U, 0x20U); /* SPTEF: transmit buffer empty. */
    if (result == USER_MA730_OK)
    {
        RSPI0.SPDR.WORD.H = tx;       /* Same word access as generated driver. */
        result = ma730_wait(0x80U, 0x80U); /* SPRF: receive buffer full. */
    }
    if (result == USER_MA730_OK)
    {
        received = RSPI0.SPDR.WORD.H;
        result = ma730_wait(0x22U, 0x20U); /* SPTEF=1 and IDLNF=0. */
    }
    /* Allow SSL negation delay even after reception completes. */
    ma730_delay(2U);
    RSPI0.SPCR.BIT.SPE = 0U;
    if (result == USER_MA730_OK)
    {
        *rx = received;
    }
    return result;
}
#endif

static uint8_t s_initialized;

static uint8_t ma730_write_mask(uint8_t reg)
{
    switch (reg)
    {
        case USER_MA730_REG_ZERO_LSB:
        case USER_MA730_REG_ZERO_MSB:
        case USER_MA730_REG_BCT:
        case USER_MA730_REG_PPT_MSB: return 0xFFU;
        case USER_MA730_REG_TRIM_ENABLE: return 0x03U;
        case USER_MA730_REG_PPT_INDEX:
        case USER_MA730_REG_MAG_THRESHOLD: return 0xFCU;
        case USER_MA730_REG_DIRECTION: return 0x80U;
        default: return 0U;
    }
}

static user_ma730_status_t ma730_frame(uint16_t tx, uint16_t *rx)
{
    user_ma730_status_t result;
    ma730_delay(2U); /* >=750 ns before/after register readout. */
    result = ma730_hw_transfer(tx, rx);
    ma730_delay(2U);
    if (result != USER_MA730_OK)
    {
        s_initialized = 0U; /* Pending device response may be unknown. */
    }
    return result;
}

static user_ma730_status_t ma730_response(uint8_t *value)
{
    uint16_t rx;
    user_ma730_status_t result = ma730_frame(0U, &rx);
    if (result != USER_MA730_OK) return result;
    if ((rx & 0xFFU) != 0U)
    {
        s_initialized = 0U;
        return USER_MA730_ERROR_PROTOCOL;
    }
    *value = (uint8_t)(rx >> 8);
    return USER_MA730_OK;
}

user_ma730_status_t User_MA730_Init(uint8_t ssl)
{
    uint16_t discard;
    user_ma730_status_t result;
    if (ssl > 3U) return USER_MA730_ERROR_ARGUMENT;
    s_initialized = 0U;
    result = ma730_hw_init(ssl);
    if (result != USER_MA730_OK) return result;
    ma730_delay(300000UL); /* Power-up spec 260 ms; also covers pending NVM. */
    result = ma730_frame(0U, &discard); /* Drain possible prior register reply. */
    if (result == USER_MA730_OK) s_initialized = 1U;
    return result;
}

user_ma730_status_t User_MA730_ReadAngle16(uint16_t *angle)
{
    if (angle == NULL) return USER_MA730_ERROR_ARGUMENT;
    if (s_initialized == 0U) return USER_MA730_ERROR_NOT_INITIALIZED;
    return ma730_frame(0U, angle);
}

user_ma730_status_t User_MA730_ReadAngleRadians(float *angle)
{
    uint16_t raw;
    user_ma730_status_t result;
    if (angle == NULL) return USER_MA730_ERROR_ARGUMENT;
    result = User_MA730_ReadAngle16(&raw);
    if (result == USER_MA730_OK) *angle = (float)raw * (6.283185307179586f / 65536.0f);
    return result;
}

user_ma730_status_t User_MA730_ReadAngleDegrees(float *angle)
{
    uint16_t raw;
    user_ma730_status_t result;
    if (angle == NULL) return USER_MA730_ERROR_ARGUMENT;
    result = User_MA730_ReadAngle16(&raw);
    if (result == USER_MA730_OK) *angle = (float)raw * (360.0f / 65536.0f);
    return result;
}

user_ma730_status_t User_MA730_ReadRegister(uint8_t reg, uint8_t *value)
{
    uint16_t discard;
    user_ma730_status_t result;
    if ((value == NULL) || ((ma730_write_mask(reg) == 0U) &&
        (reg != USER_MA730_REG_MAG_STATUS))) return USER_MA730_ERROR_ARGUMENT;
    if (s_initialized == 0U) return USER_MA730_ERROR_NOT_INITIALIZED;
    result = ma730_frame((uint16_t)(0x4000U | ((uint16_t)reg << 8)), &discard);
    if (result != USER_MA730_OK) return result;
    return ma730_response(value);
}

user_ma730_status_t User_MA730_UpdateRegisterBits(uint8_t reg, uint8_t mask, uint8_t value)
{
    uint8_t before, after, verify, allowed = ma730_write_mask(reg);
    uint16_t discard;
    user_ma730_status_t result;
    if ((allowed == 0U) || (mask == 0U) || ((mask & (uint8_t)~allowed) != 0U) ||
        ((value & (uint8_t)~mask) != 0U)) return USER_MA730_ERROR_ARGUMENT;
    result = User_MA730_ReadRegister(reg, &before);
    if (result != USER_MA730_OK) return result;
    after = (uint8_t)((before & (uint8_t)~mask) | value);
    if (after == before) return USER_MA730_OK;
    result = ma730_frame((uint16_t)(0x8000U | ((uint16_t)reg << 8) | after), &discard);
    /* Even a failed host transfer may have delivered the write command. */
    ma730_delay(21000UL);
    if (result != USER_MA730_OK) return result;
    result = ma730_response(&verify);
    if (result != USER_MA730_OK) return result;
    if ((verify & allowed) != (after & allowed)) return USER_MA730_ERROR_VERIFY;
    result = User_MA730_ReadRegister(reg, &verify);
    if (result != USER_MA730_OK) return result;
    return ((verify & allowed) == (after & allowed)) ? USER_MA730_OK : USER_MA730_ERROR_VERIFY;
}

user_ma730_status_t User_MA730_WriteRegister(uint8_t reg, uint8_t value)
{
    uint8_t mask = ma730_write_mask(reg);
    return User_MA730_UpdateRegisterBits(reg, mask, (uint8_t)(value & mask));
}

user_ma730_status_t User_MA730_ReadMagneticStatus(user_ma730_magnetic_status_t *status)
{
    uint8_t value;
    user_ma730_status_t result;
    if (status == NULL) return USER_MA730_ERROR_ARGUMENT;
    result = User_MA730_ReadRegister(USER_MA730_REG_MAG_STATUS, &value);
    if (result == USER_MA730_OK)
    {
        status->low = (uint8_t)((value >> 6) & 1U);
        status->high = (uint8_t)((value >> 7) & 1U);
    }
    return result;
}

user_ma730_status_t User_MA730_GetZeroRaw(uint16_t *zero)
{
    uint8_t lo, hi;
    user_ma730_status_t result;
    if (zero == NULL) return USER_MA730_ERROR_ARGUMENT;
    result = User_MA730_ReadRegister(USER_MA730_REG_ZERO_LSB, &lo);
    if (result != USER_MA730_OK) return result;
    result = User_MA730_ReadRegister(USER_MA730_REG_ZERO_MSB, &hi);
    if (result == USER_MA730_OK) *zero = (uint16_t)(((uint16_t)hi << 8) | lo);
    return result;
}

user_ma730_status_t User_MA730_SetZeroRaw(uint16_t zero)
{
    user_ma730_status_t result = User_MA730_WriteRegister(USER_MA730_REG_ZERO_LSB, (uint8_t)zero);
    if (result != USER_MA730_OK) return result;
    return User_MA730_WriteRegister(USER_MA730_REG_ZERO_MSB, (uint8_t)(zero >> 8));
}

user_ma730_status_t User_MA730_GetDirection(user_ma730_direction_t *direction)
{
    uint8_t value;
    user_ma730_status_t result;
    if (direction == NULL) return USER_MA730_ERROR_ARGUMENT;
    result = User_MA730_ReadRegister(USER_MA730_REG_DIRECTION, &value);
    if (result == USER_MA730_OK) *direction = (user_ma730_direction_t)((value >> 7) & 1U);
    return result;
}

user_ma730_status_t User_MA730_SetDirection(user_ma730_direction_t direction)
{
    if ((direction != USER_MA730_CLOCKWISE) && (direction != USER_MA730_COUNTERCLOCKWISE))
        return USER_MA730_ERROR_ARGUMENT;
    return User_MA730_UpdateRegisterBits(USER_MA730_REG_DIRECTION, 0x80U, (uint8_t)((uint8_t)direction << 7));
}

user_ma730_status_t User_MA730_GetPulsesPerTurn(uint16_t *pulses)
{
    uint8_t lo, hi;
    user_ma730_status_t result;
    if (pulses == NULL) return USER_MA730_ERROR_ARGUMENT;
    result = User_MA730_ReadRegister(USER_MA730_REG_PPT_INDEX, &lo);
    if (result != USER_MA730_OK) return result;
    result = User_MA730_ReadRegister(USER_MA730_REG_PPT_MSB, &hi);
    if (result == USER_MA730_OK) *pulses = (uint16_t)((((uint16_t)hi << 2) | (lo >> 6)) + 1U);
    return result;
}

user_ma730_status_t User_MA730_SetPulsesPerTurn(uint16_t pulses)
{
    user_ma730_status_t result;
    uint16_t ppt;
    if ((pulses < 1U) || (pulses > 1024U)) return USER_MA730_ERROR_ARGUMENT;
    ppt = (uint16_t)(pulses - 1U);
    result = User_MA730_UpdateRegisterBits(USER_MA730_REG_PPT_INDEX, 0xC0U, (uint8_t)((ppt & 3U) << 6));
    if (result != USER_MA730_OK) return result;
    return User_MA730_WriteRegister(USER_MA730_REG_PPT_MSB, (uint8_t)(ppt >> 2));
}
