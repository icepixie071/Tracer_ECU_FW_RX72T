/***********************************************************************************************************************
* File Name    : User_MA730.c
* Device(s)    : R5F572TFAxFP
* Description  : MA730 polling wrapper for RX72T RSPI0.
***********************************************************************************************************************/

/***********************************************************************************************************************
Pragma directive
***********************************************************************************************************************/

/***********************************************************************************************************************
Includes
***********************************************************************************************************************/
#include "User_MA730.h"
#include "r_cg_macrodriver.h"
#include "Config_RSPI0.h"

/***********************************************************************************************************************
Macro definitions
***********************************************************************************************************************/
/* Read angle, or receive a pending register reply without issuing a new register command. */
#define MA730_CMD_READ_ANGLE    (0x0000U)

#define MA730_REG_ZERO_LOW      (0x00U)
#define MA730_REG_ZERO_HIGH     (0x01U)

/***********************************************************************************************************************
Global variables and functions
***********************************************************************************************************************/

/***********************************************************************************************************************
* Function Name: User_MA730_Init
* Description  : Initialize RSPI0 polling access and discard a pending reply.
* Arguments    : ssl - slave select index (0 to 3)
* Return Value : None
***********************************************************************************************************************/

void User_MA730_Init(uint8_t ssl)
{
	volatile uint8_t dummy;

	/* Bus timing and format are configured by R_Config_RSPI0_Create(). */
	/* Disable ICU interrupts and SPE. */
	R_Config_RSPI0_Stop();
	/* Polling: no SPI interrupts. */
	RSPI0.SPCR.BYTE = _08_RSPI_MASTER_MODE;
	RSPI0.SPCR2.BIT.SPIIE = 0U;
	RSPI0.SPCMD0.BIT.SSLA = ssl;

	dummy = RSPI0.SPSR.BYTE;
	RSPI0.SPSR.BYTE = 0xA0U;
	(void)dummy;
	/* CS releases after each frame. */
	RSPI0.SPCR.BIT.SPE = 1U;

	(void)R_BSP_SoftwareDelay(300U, BSP_DELAY_MILLISECS);
	/* Discard any pending reply. */
	(void)User_MA730_Transfer16(MA730_CMD_READ_ANGLE);
}

/***********************************************************************************************************************
* Function Name: User_MA730_Transfer16
* Description  : Transfer one 16-bit full-duplex frame using polling.
* Arguments    : tx - transmit data
* Return Value : Received 16-bit frame
***********************************************************************************************************************/

uint16_t User_MA730_Transfer16(uint16_t tx)
{
	uint16_t rx;

	while (RSPI0.SPSR.BIT.SPTEF == 0U)
	{
		/* Wait for the hardware flag. */
	}
	RSPI0.SPDR.WORD.H = tx;
	while (RSPI0.SPSR.BIT.SPRF == 0U)
	{
		/* Wait for the hardware flag. */
	}
	rx = RSPI0.SPDR.WORD.H;
	while (RSPI0.SPSR.BIT.IDLNF != 0U)
	{
		/* Wait for the hardware flag. */
	}
	return rx;
}

/***********************************************************************************************************************
* Function Name: User_MA730_ReadAngle
* Description  : Read the absolute mechanical angle in the 16-bit SPI format.
* Arguments    : None
* Return Value : Raw angle; one revolution corresponds to 65536 counts
***********************************************************************************************************************/

uint16_t User_MA730_ReadAngle(void)
{
	return User_MA730_Transfer16(MA730_CMD_READ_ANGLE);
}

/***********************************************************************************************************************
* Function Name: User_MA730_ReadRegister
* Description  : Read an MA730 register using two SPI frames.
* Arguments    : reg - register address (0 to 31)
* Return Value : Register data from the upper response byte
***********************************************************************************************************************/

uint8_t User_MA730_ReadRegister(uint8_t reg)
{
	uint16_t reply;

	/* First frame: 010 + address[4:0] + 00000000. */
	(void)User_MA730_Transfer16((uint16_t)(0x4000U | ((uint16_t)(reg & 0x1FU) << 8)));
	(void)R_BSP_SoftwareDelay(1U, BSP_DELAY_MICROSECS);

	/* Second frame returns register data in the upper byte. */
	reply = User_MA730_Transfer16(MA730_CMD_READ_ANGLE);
	(void)R_BSP_SoftwareDelay(1U, BSP_DELAY_MICROSECS);
	return (uint8_t)(reply >> 8);
}

/***********************************************************************************************************************
* Function Name: User_MA730_WriteRegister
* Description  : Write an MA730 NVM register and wait for programming.
* Arguments    : reg - register address (0 to 31); value - data to write
* Return Value : Write response byte; not verified against value
***********************************************************************************************************************/

uint8_t User_MA730_WriteRegister(uint8_t reg, uint8_t value)
{
	uint16_t reply;

	/* First frame: 100 + address[4:0] + data[7:0]. */
	(void)User_MA730_Transfer16((uint16_t)(0x8000U | ((uint16_t)(reg & 0x1FU) << 8) | value));
	/* NVM needs >=20 ms. */
	(void)R_BSP_SoftwareDelay(21U, BSP_DELAY_MILLISECS);

	/* Return the write response directly; the caller may compare it. */
	reply = User_MA730_Transfer16(MA730_CMD_READ_ANGLE);
	(void)R_BSP_SoftwareDelay(1U, BSP_DELAY_MICROSECS);
	return (uint8_t)(reply >> 8);
}

/***********************************************************************************************************************
* Function Name: User_MA730_SetZeroPosition
* Description  : Set the sensor zero angle used by the ABZ index.
* Arguments    : angle - uncorrected mechanical angle (65536 counts per revolution)
* Return Value : true if both register bytes match the requested setting
***********************************************************************************************************************/

bool User_MA730_SetZeroPosition(uint16_t angle)
{
	uint16_t zero;
	uint8_t low;
	uint8_t high;

	/* The Z registers store the complementary angle. */
	zero    = (uint16_t)(0U - angle);
	low     = (uint8_t)zero;
	high    = (uint8_t)(zero >> 8);

	if (User_MA730_ReadRegister(MA730_REG_ZERO_LOW) != low)
	{
		if (User_MA730_WriteRegister(MA730_REG_ZERO_LOW, low) != low)
		{
			return false;
		}
	}
	if (User_MA730_ReadRegister(MA730_REG_ZERO_HIGH) != high)
	{
		if (User_MA730_WriteRegister(MA730_REG_ZERO_HIGH, high) != high)
		{
			return false;
		}
	}
	return true;
}
