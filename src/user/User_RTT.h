/***********************************************************************************************************************
* File Name    : User_RTT.h
* Version      : 0.0.2
* Device(s)    : R5F572TFAxFP
* Description  : J-Link RTT text and float waveform output (non-blocking).
* Creation Date: 2026-09-29
***********************************************************************************************************************/

#ifndef USER_RTT_H
#define USER_RTT_H

/***********************************************************************************************************************
Includes
***********************************************************************************************************************/
#include <stdint.h>

/***********************************************************************************************************************
Macro definitions (Register bit)
***********************************************************************************************************************/

/***********************************************************************************************************************
Macro definitions
***********************************************************************************************************************/
#define USER_RTT_BUFFER_SIZE		(1024U)		// Usable capacity: size - 1 bytes
#define USER_RTT_PRINTF_SIZE		(256U)		// Includes terminating null character
#define USER_RTT_SCOPE_BUFFER_SIZE	(4096U)		// Channel 1: timestamp + four floats

/***********************************************************************************************************************
Typedef definitions
***********************************************************************************************************************/

/***********************************************************************************************************************
Global functions
***********************************************************************************************************************/
/*
 * Call User_RTT_Init() once at startup, before any output.
 * Call channel 0 output functions from ONE execution context (normally main).
 * Channel 1 ScopeWrite may run in one control ISR independently of channel 0.
 * Each channel is single-writer: do not mix main-loop, ISR or task writers on it.
 * Init must not run concurrently with output or an active RTT host connection.
 * No host wait is performed. If a complete message does not fit, nothing is written.
 * Return value: bytes queued, or 0 if uninitialized, invalid, empty or full.
 * WriteString/Printf do not append a newline. Use "\r\n" explicitly.
 * Printf rejects formatting errors and results >= USER_RTT_PRINTF_SIZE bytes.
 * Printf uses the C99 vsnprintf library and USER_RTT_PRINTF_SIZE bytes of stack
 * plus the library's own stack; use it outside time-critical control interrupts.
 * This standalone implementation must not be linked with SEGGER_RTT.c.
 * Add User_RTT.c to the CS+ project and select channel 0 in J-Link RTT Viewer.
 * If automatic detection fails, use the RAM address of _SEGGER_RTT from the map.
 */
void User_RTT_Init(void);
uint32_t User_RTT_Write(const void *p_data, uint32_t size);
uint32_t User_RTT_WriteString(const char *p_string);
uint32_t User_RTT_PutChar(char data);
uint32_t User_RTT_Printf(const char *p_format, ...);

/* J-Scope RTT-Normal output on channel 1, named "JScope_t4f4f4f4f4".
 * Call Init before enabling the sampling ISR. Each call sends one 20-byte packet:
 * uint32_t timestamp in microseconds, then four IEEE-754 binary32 values in order.
 * Timestamp must represent sampling time and advance even when a packet is lost.
 * Use a hardware time source or accumulate the known control-loop period in us.
 * The 32-bit timestamp wraps after about 71.6 minutes; start a new capture before
 * rollover if the host does not handle it. Do not reset it during a capture.
 * Call ScopeWrite at the end of the control calculation to capture coherent values.
 * No formatting, heap allocation, interrupt masking or host wait is performed.
 * A full buffer drops the complete sample; ScopeGetDropped reports a saturating
 * count since Init. Return: 20 bytes queued, or 0 if uninitialized/full/invalid.
 * Values are generic: for example id, iq, id_ref, iq_ref. Keep their order fixed.
 * In J-Scope select RTT (Normal), not RTT-Plus; channel 0 stays text-only.
 */
uint32_t User_RTT_ScopeWrite(uint32_t timestamp_us, float value0, float value1, float value2, float value3);
uint32_t User_RTT_ScopeGetDropped(void);

#endif
