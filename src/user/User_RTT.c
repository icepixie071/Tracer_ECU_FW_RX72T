/***********************************************************************************************************************
* File Name    : User_RTT.c
* Version      : 0.0.2
* Device(s)    : R5F572TFAxFP
* Description  : J-Link RTT text and float waveform output (non-blocking).
* Creation Date: 2026-09-29
***********************************************************************************************************************/

/***********************************************************************************************************************
Pragma directive
***********************************************************************************************************************/

/***********************************************************************************************************************
Includes
***********************************************************************************************************************/
#include "User_RTT.h"
#include <stddef.h>
#include <stdarg.h>
#include <stdio.h>
#include <float.h>

/***********************************************************************************************************************
Macro definitions
***********************************************************************************************************************/
#if (USER_RTT_BUFFER_SIZE < 2U)
#error USER_RTT_BUFFER_SIZE must be at least 2
#endif
#if (USER_RTT_SCOPE_BUFFER_SIZE < 21U)
#error USER_RTT_SCOPE_BUFFER_SIZE must hold at least one 20-byte packet plus one byte
#endif
#if (USER_RTT_PRINTF_SIZE < 2U)
#error USER_RTT_PRINTF_SIZE must be at least 2
#endif

/***********************************************************************************************************************
Typedef definitions
***********************************************************************************************************************/
/* RTT wire layout: https://github.com/SEGGERMicro/RTT (RTT/SEGGER_RTT.h).
 * Keep field order and 32-bit layout. RX72T internal RAM needs no data-cache maintenance.
 */
typedef struct
{
	const char *p_name;
	volatile char *p_buffer;
	uint32_t size;
	uint32_t write_offset;
	uint32_t read_offset;
	uint32_t flags;
}
user_rtt_up_buffer_t;

typedef struct
{
	char id[16];
	int32_t up_count;
	int32_t down_count;
	user_rtt_up_buffer_t up[2];
}
user_rtt_control_block_t;

typedef struct
{
	uint32_t timestamp_us;
	float value[4];
}
user_rtt_scope_sample_t;

/* Fail compilation if compiler options change the RTT wire layout. */
typedef char user_rtt_layout_check_t[
	(sizeof(void *) == 4U && sizeof(user_rtt_up_buffer_t) == 24U &&
	 offsetof(user_rtt_control_block_t, up) == 24U &&
	 sizeof(user_rtt_control_block_t) == 72U) ? 1 : -1];
typedef char user_rtt_scope_layout_check_t[
	(sizeof(float) == 4U && FLT_RADIX == 2 && FLT_MANT_DIG == 24 && FLT_MAX_EXP == 128 &&
	 offsetof(user_rtt_scope_sample_t, value) == 4U &&
	 sizeof(user_rtt_scope_sample_t) == 20U) ? 1 : -1];

/***********************************************************************************************************************
Global variables and functions
***********************************************************************************************************************/
/* Global symbol used by J-Link. The control block and data buffer reside in RAM.
 * Volatile accesses publish buffer data before the write offset, and observe host reads.
 */
volatile user_rtt_control_block_t _SEGGER_RTT;
static volatile char s_rtt_buffer[USER_RTT_BUFFER_SIZE];
static volatile char s_rtt_scope_buffer[USER_RTT_SCOPE_BUFFER_SIZE];
static volatile uint32_t s_rtt_scope_dropped = 0U;
static uint8_t s_rtt_initialized = 0U;
static uint32_t User_RTT_WriteChannel(uint32_t channel, const void *p_data, uint32_t size);

/***********************************************************************************************************************
* Function Name: User_RTT_Init
* Description  : Initialize text and scope up channels, no down channels. Call at startup.
* Arguments    : None
* Return Value : None
***********************************************************************************************************************/

void User_RTT_Init(void)
{
	uint32_t i;

	if (s_rtt_initialized != 0U)
	{
		return;
	}

	for (i = 0U; i < sizeof(_SEGGER_RTT.id); i++)
	{
		_SEGGER_RTT.id[i] = '\0';
	}
	_SEGGER_RTT.up_count = 2;
	_SEGGER_RTT.down_count = 0;
	_SEGGER_RTT.up[0].p_name = "Terminal";
	_SEGGER_RTT.up[0].p_buffer = s_rtt_buffer;
	_SEGGER_RTT.up[0].size = USER_RTT_BUFFER_SIZE;
	_SEGGER_RTT.up[0].write_offset = 0U;
	_SEGGER_RTT.up[0].read_offset = 0U;
	_SEGGER_RTT.up[0].flags = 0U;		// Non-blocking, skip complete message if full
	_SEGGER_RTT.up[1].p_name = "JScope_t4f4f4f4f4";
	_SEGGER_RTT.up[1].p_buffer = s_rtt_scope_buffer;
	_SEGGER_RTT.up[1].size = USER_RTT_SCOPE_BUFFER_SIZE;
	_SEGGER_RTT.up[1].write_offset = 0U;
	_SEGGER_RTT.up[1].read_offset = 0U;
	_SEGGER_RTT.up[1].flags = 0U;
	s_rtt_scope_dropped = 0U;

	/* Publish the signature last, first character last. Avoid a full signature in ROM. */
	_SEGGER_RTT.id[1] = 'E';
	_SEGGER_RTT.id[2] = 'G';
	_SEGGER_RTT.id[3] = 'G';
	_SEGGER_RTT.id[4] = 'E';
	_SEGGER_RTT.id[5] = 'R';
	_SEGGER_RTT.id[6] = ' ';
	_SEGGER_RTT.id[7] = 'R';
	_SEGGER_RTT.id[8] = 'T';
	_SEGGER_RTT.id[9] = 'T';
	_SEGGER_RTT.id[0] = 'S';
	s_rtt_initialized = 1U;
}

/***********************************************************************************************************************
* Function Name: User_RTT_Write
* Description  : Queue a complete binary message without waiting for the host.
* Arguments    : p_data - source buffer; size - number of bytes
* Return Value : Number of bytes queued, or 0 if the message was skipped
***********************************************************************************************************************/

uint32_t User_RTT_Write(const void *p_data, uint32_t size)
{
	return User_RTT_WriteChannel(0U, p_data, size);
}

/***********************************************************************************************************************
* Function Name: User_RTT_WriteChannel
* Description  : Publish a complete packet on a single-writer channel; never wait for host.
* Arguments    : channel - up channel index; p_data - source; size - byte count
* Return Value : Number of bytes queued, or 0 if the message was skipped
***********************************************************************************************************************/

static uint32_t User_RTT_WriteChannel(uint32_t channel, const void *p_data, uint32_t size)
{
	const unsigned char *p_source;
	volatile user_rtt_up_buffer_t *p_channel;
	volatile char *p_buffer;
	uint32_t buffer_size;
	uint32_t write_offset;
	uint32_t read_offset;
	uint32_t free_size;
	uint32_t i;

	if ((s_rtt_initialized == 0U) || (p_data == NULL) ||
		(size == 0U) || (channel >= 2U))
	{
		return 0U;
	}

	p_channel = &_SEGGER_RTT.up[channel];
	p_buffer = p_channel->p_buffer;
	buffer_size = p_channel->size;
	write_offset = p_channel->write_offset;
	read_offset = p_channel->read_offset;
	if ((size >= buffer_size) || (write_offset >= buffer_size) || (read_offset >= buffer_size))
	{
		return 0U;
	}
	if (read_offset > write_offset)
	{
		free_size = read_offset - write_offset - 1U;
	}
	else
	{
		free_size = buffer_size - write_offset + read_offset - 1U;
	}
	if (size > free_size)
	{
		return 0U;
	}

	p_source = (const unsigned char *)p_data;
	for (i = 0U; i < size; i++)
	{
		p_buffer[write_offset] = (char)p_source[i];
		write_offset++;
		if (write_offset >= buffer_size)
		{
			write_offset = 0U;
		}
	}
	p_channel->write_offset = write_offset;
	return size;
}

/***********************************************************************************************************************
* Function Name: User_RTT_WriteString
* Description  : Queue a null-terminated string without its terminator or added newline.
* Arguments    : p_string - null-terminated string
* Return Value : Number of bytes queued, or 0 if the message was skipped
***********************************************************************************************************************/

uint32_t User_RTT_WriteString(const char *p_string)
{
	uint32_t size;

	if ((s_rtt_initialized == 0U) || (p_string == NULL))
	{
		return 0U;
	}
	for (size = 0U; size < USER_RTT_BUFFER_SIZE; size++)
	{
		if (p_string[size] == '\0')
		{
			return User_RTT_Write(p_string, size);
		}
	}
	return 0U;
}

/***********************************************************************************************************************
* Function Name: User_RTT_PutChar
* Description  : Queue one character.
* Arguments    : data - character to output
* Return Value : 1 if queued, otherwise 0
***********************************************************************************************************************/

uint32_t User_RTT_PutChar(char data)
{
	return User_RTT_Write(&data, 1U);
}

/***********************************************************************************************************************
* Function Name: User_RTT_Printf
* Description  : Format and queue a string; reject oversized results without partial output.
* Arguments    : p_format - C99 printf format; ... - format arguments
* Return Value : Number of bytes queued, or 0 on formatting error, overflow or skipped output
***********************************************************************************************************************/

uint32_t User_RTT_Printf(const char *p_format, ...)
{
	char buffer[USER_RTT_PRINTF_SIZE];
	va_list args;
	int size;

	if ((s_rtt_initialized == 0U) || (p_format == NULL))
	{
		return 0U;
	}
	va_start(args, p_format);
	size = vsnprintf(buffer, sizeof(buffer), p_format, args);
	va_end(args);
	if ((size <= 0) || ((uint32_t)size >= sizeof(buffer)))
	{
		return 0U;
	}
	return User_RTT_Write(buffer, (uint32_t)size);
}

/***********************************************************************************************************************
* Function Name: User_RTT_ScopeWrite
* Description  : Send sampling time and four floats to J-Scope without text conversion.
* Arguments    : timestamp_us - sample time in us; value0..value3 - sampled float values
* Return Value : 20 if queued, otherwise 0 (complete packet skipped)
***********************************************************************************************************************/

uint32_t User_RTT_ScopeWrite(uint32_t timestamp_us, float value0, float value1, float value2, float value3)
{
	user_rtt_scope_sample_t sample;
	uint32_t written;

	if (s_rtt_initialized == 0U)
	{
		return 0U;
	}
	sample.timestamp_us = timestamp_us;
	sample.value[0] = value0;
	sample.value[1] = value1;
	sample.value[2] = value2;
	sample.value[3] = value3;
	written = User_RTT_WriteChannel(1U, &sample, sizeof(sample));
	if ((written == 0U) && (s_rtt_scope_dropped != UINT32_MAX))
	{
		s_rtt_scope_dropped++;
	}
	return written;
}

/***********************************************************************************************************************
* Function Name: User_RTT_ScopeGetDropped
* Description  : Read the number of skipped scope samples since startup (saturates).
* Arguments    : None
* Return Value : Skipped sample count; may be read from main while the ISR is sampling
***********************************************************************************************************************/

uint32_t User_RTT_ScopeGetDropped(void)
{
	return s_rtt_scope_dropped;
}
