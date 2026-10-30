#ifndef USER_MA730_H
#define USER_MA730_H

#include <stdint.h>

/* MA730 Rev.1.1, RSPI0, blocking/polled, SPI mode 3, 16-bit MSB-first.
 * Call from ONE main-loop/task context only, not a control ISR.
 * The wrapper exclusively owns RSPI0 after Init. Do not subsequently call
 * R_Config_RSPI0_Start/Send_Receive or use another RSPI0 driver concurrently.
 * Call R_Config_RSPI0_Create() before Init (normally done by BSP/main).
 * Init configures the bus only: it does NOT program the sensor's NVM.
 * Init waits 300 ms for sensor power-up and flushes a pending read response.
 * The sensor must already be powered when Init is called.
 *
 * ssl: 0=PA3, 1=PA2, 2=PE0, 3=PE1 in the CURRENT generated pin configuration.
 * RSPCK=PB3, MOSI=PB0, MISO=PA5. Choose ssl to match the actual CS wiring.
 * Calls are not reentrant. No mutex or interrupt exclusion is supplied.
 * Re-run Init after a bus/timeout/protocol error. Outputs are unchanged on error.
 * A timeout is a bounded polling budget, not a hardware wall-clock deadline.
 * Interrupts remain enabled during all waits.
 *
 * ReadAngle16 returns all 16 angle bits (0..65535), NOT a 14-bit word.
 * MA730 effective resolution is ~14 bits but its serial output length is 16.
 * Angle has no CRC/ACK: OK means transfer completed, not proof of connection.
 * Check magnetic status and plausibility before using the angle for control.
 *
 * ALL setters program sensor NVM (rated 1000 writes at 25 C). Each changed
 * byte waits 21 ms and is verified; unchanged values are not rewritten.
 * Do not put setters in a periodic loop. No automatic write retry is done.
 * Multi-byte setters are not power-fail atomic: failure can leave partial
 * configuration. Read it back before use. Zero/direction/PPT changes invalidate
 * existing encoder-to-motor calibration/ABZ tracking as applicable.
 * ZeroRaw is the sensor Z register value, NOT the motor electrical offset:
 * sensor output = native angle + Z (mod 65536), before direction convention.
 */

typedef enum
{
    USER_MA730_OK = 0,
    USER_MA730_ERROR_ARGUMENT,
    USER_MA730_ERROR_NOT_INITIALIZED,
    USER_MA730_ERROR_BUSY,
    USER_MA730_ERROR_TIMEOUT,
    USER_MA730_ERROR_SPI,
    USER_MA730_ERROR_PROTOCOL,
    USER_MA730_ERROR_VERIFY
} user_ma730_status_t;

typedef enum
{
    USER_MA730_CLOCKWISE = 0,       /* Viewed from top of sensor package. */
    USER_MA730_COUNTERCLOCKWISE = 1
} user_ma730_direction_t;

typedef struct
{
    uint8_t low;                   /* MGL: field below configured threshold. */
    uint8_t high;                  /* MGH: field above configured threshold. */
} user_ma730_magnetic_status_t;

#define USER_MA730_REG_ZERO_LSB       (0x00U)
#define USER_MA730_REG_ZERO_MSB       (0x01U)
#define USER_MA730_REG_BCT            (0x02U)
#define USER_MA730_REG_TRIM_ENABLE    (0x03U)
#define USER_MA730_REG_PPT_INDEX      (0x04U)
#define USER_MA730_REG_PPT_MSB        (0x05U)
#define USER_MA730_REG_MAG_THRESHOLD  (0x06U)
#define USER_MA730_REG_DIRECTION      (0x09U)
#define USER_MA730_REG_MAG_STATUS     (0x1BU)

user_ma730_status_t User_MA730_Init(uint8_t ssl);
user_ma730_status_t User_MA730_ReadAngle16(uint16_t *angle);
user_ma730_status_t User_MA730_ReadAngleRadians(float *angle);
user_ma730_status_t User_MA730_ReadAngleDegrees(float *angle);

/* Only documented register addresses are accepted. MAG_STATUS is read-only.
 * Writes preserve reserved bits. UpdateRegisterBits rejects reserved-bit masks
 * and values with bits outside mask. It can set BCT, ETX/ETY, ILIP, MGLT/MGHT.
 */
user_ma730_status_t User_MA730_ReadRegister(uint8_t reg, uint8_t *value);
user_ma730_status_t User_MA730_WriteRegister(uint8_t reg, uint8_t value);
user_ma730_status_t User_MA730_UpdateRegisterBits(uint8_t reg, uint8_t mask, uint8_t value);
user_ma730_status_t User_MA730_ReadMagneticStatus(user_ma730_magnetic_status_t *status);
user_ma730_status_t User_MA730_GetZeroRaw(uint16_t *zero);
user_ma730_status_t User_MA730_SetZeroRaw(uint16_t zero);
user_ma730_status_t User_MA730_GetDirection(user_ma730_direction_t *direction);
user_ma730_status_t User_MA730_SetDirection(user_ma730_direction_t direction);
/* Pulses/channel/revolution: 1..1024. 1024 gives 4096 quadrature counts/rev. */
user_ma730_status_t User_MA730_GetPulsesPerTurn(uint16_t *pulses);
user_ma730_status_t User_MA730_SetPulsesPerTurn(uint16_t pulses);

#endif
