/*
* Copyright (c) 2016 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
* File Name        : Config_SCI11.h
* Component Version: 1.12.0
* Device(s)        : R5F572TFAxFP
* Description      : This file implements device driver for Config_SCI11.
***********************************************************************************************************************/

#ifndef CFG_Config_SCI11_H
#define CFG_Config_SCI11_H

/***********************************************************************************************************************
Includes
***********************************************************************************************************************/
#include "r_cg_sci.h"

/***********************************************************************************************************************
Macro definitions (Register bit)
***********************************************************************************************************************/

/***********************************************************************************************************************
Macro definitions
***********************************************************************************************************************/

/***********************************************************************************************************************
Typedef definitions
***********************************************************************************************************************/

/***********************************************************************************************************************
Global functions
***********************************************************************************************************************/
void R_Config_SCI11_Create(void);
void R_Config_SCI11_Create_UserInit(void);
void R_Config_SCI11_Start(void);
void R_Config_SCI11_Stop(void);
void R_Config_SCI11_IIC_Master_Send(uint8_t adr, uint8_t * const tx_buf, uint16_t tx_num);
void R_Config_SCI11_IIC_Master_Receive(uint8_t adr, uint8_t * const rx_buf, uint16_t rx_num);
void R_Config_SCI11_IIC_StartCondition(void);
void R_Config_SCI11_IIC_StopCondition(void);
void r_Config_SCI11_transmitend_interrupt(void);
static void r_Config_SCI11_callback_transmitend(void);
static void r_Config_SCI11_callback_receiveend(void);
/* Start user code for function. Do not edit comment generated here */
/* End user code. Do not edit comment generated here */
#endif
