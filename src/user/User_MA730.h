/***********************************************************************************************************************
* File Name    : User_MA730.h
* Device(s)    : R5F572TFAxFP
* Description  : Public interface for the MA730 RSPI0 polling wrapper.
***********************************************************************************************************************/

#ifndef USER_MA730_H
#define USER_MA730_H

/***********************************************************************************************************************
Includes
***********************************************************************************************************************/
#include <stdbool.h>
#include <stdint.h>

/***********************************************************************************************************************
Global functions
***********************************************************************************************************************/

/**
 * @brief Initialize polling access to the MA730 on the selected RSPI0 slave select.
 * @param[in] ssl Slave select index (0 to 3), matching the CS wiring.
 * @return None.
 * @pre Call R_Config_RSPI0_Create() before this function.
 * @details Current pins: SSL0=PA3, SSL1=PA2, SSL2=PE0, SSL3=PE1.
 *          SCLK=PB3, MOSI=PB0, MISO=PA5. Assumes PCLKA=100 MHz.
 *          Create must supply mode 3, 16-bit MSB-first, 25 MHz, CS release per frame,
 *          and delays SPCKD=2, SSLND=1, SPND=3 (all enabled).
 *          Waits 300 ms during initialization; does not write sensor configuration.
 * @note RSPI0 is exclusive: do not call generated Start/Send_Receive after Init.
 *       All wrapper functions require a single caller. There is no argument checking,
 *       timeout or error recovery. A hardware fault can cause an indefinite wait.
 */
void User_MA730_Init(uint8_t ssl);

/**
 * @brief Transfer one full-duplex 16-bit frame, releasing CS after the frame.
 * @param[in] tx Transmit data; 0 reads an angle when no register reply is pending.
 * @return Received 16-bit frame.
 * @pre Initialize the wrapper with User_MA730_Init().
 * @note Raw commands require caller-managed inter-frame/NVM waits and response
 *       draining. Use the register functions below for normal register access.
 *       No CRC, connection detection or polling timeout is provided.
 */
uint16_t User_MA730_Transfer16(uint16_t tx);

/**
 * @brief Read the absolute mechanical angle in the 16-bit SPI format.
 * @return Raw angle scaled to 65536 counts per revolution (0 to less than 360 degrees).
 * @pre Initialize the wrapper with User_MA730_Init(). No register reply may be pending.
 * @note The MA730 provides 14 useful bits, left-aligned in the returned word.
 *       Convert to radians with (float)raw * (2.0f * pi / 65536.0f).
 *       This is the sensor angle, not a calibrated motor electrical angle.
 *       Uses one blocking transfer; the existing single-caller and no-timeout rules apply.
 */
uint16_t User_MA730_ReadAngle(void);

/**
 * @brief Read an MA730 register using a command frame and a response frame.
 * @param[in] reg Register address (0 to 31); use documented addresses.
 * @return Register data from the upper byte of the response frame.
 * @pre Initialize the wrapper with User_MA730_Init().
 * @note Only the low five address bits are used. Waits 1 us after each frame.
 */
uint8_t User_MA730_ReadRegister(uint8_t reg);

/**
 * @brief Program an MA730 NVM register and return the write response.
 * @param[in] reg Register address (0 to 31); use documented addresses.
 * @param[in] value Register data to write; preserve reserved bits in the caller.
 * @return Upper byte of the write response, without verification against value.
 * @pre Initialize the wrapper with User_MA730_Init().
 * @note Only the low five address bits are used. Programs NVM on every call
 *       (1000-cycle rating at 25 C); do not write cyclically. Waits 21 ms after
 *       the command and 1 us after the response frame.
 */
uint8_t User_MA730_WriteRegister(uint8_t reg, uint8_t value);


/**
 * @brief Set the sensor zero angle used by the ABZ index and angle output.
 * @param[in] angle Uncorrected mechanical angle (65536 counts per revolution).
 * @return true if both register bytes match; false if a write response differs.
 * @pre Initialize the wrapper with User_MA730_Init().
 * @note User_MA730_ReadAngle() includes any existing zero setting.
 *       Only changed bytes are programmed in NVM, with a 21 ms wait per write.
 *       On failure, the setting may be partially updated. Retry with the same angle.
 */
bool User_MA730_SetZeroPosition(uint16_t angle);

#endif
