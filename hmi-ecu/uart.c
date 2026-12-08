/******************************************************************************
 *
 * Module: UART
 *
 * File Name: uart.c
 *
 * Description: Source file for the UART AVR driver
 *
 * Author: Mohamed Tarek
 *
 *******************************************************************************/

#include "uart.h"
#include "avr/io.h" /* To use the UART Registers */
#include "common_macros.h" /* To use the macros like SET_BIT */

/*******************************************************************************
 *                      Functions Definitions                                  *
 *******************************************************************************/

/*
 * Description :
 * Functional responsible for Initialize the UART device by:
 * 1. Setup the Frame format like number of data bits, parity bit type and number of stop bits.
 * 2. Enable the UART.
 * 3. Setup the UART baud rate.
 */
//void UART_init(uint32 baud_rate)
void UART_init(const UART_ConfigType * Config_Ptr)
{
	uint16 ubrr_value = 0;
	uint8  ucsrc_value = (1 << URSEL);

	/* U2X = 1 for double transmission speed */
	UCSRA = (1 << U2X);

	/* Receiver and transmitter on, 8-bit frame (UCSZ2 stays 0) */
	UCSRB = (1 << RXEN) | (1 << TXEN);

	/* UCSRC and UBRRH share one address on the ATmega32: a write lands in
	 * UCSRC only when URSEL is set, and a read of that address returns UBRRH.
	 * So UCSRC has to be built in a local and written once. The original
	 * CLEAR_BIT/SET_BIT version read UBRRH, wrote UBRRH, and left UCSRC at
	 * 0x80 - five data bits - which no real 8-bit peer can ever match. */
	switch (Config_Ptr->parity)
	{
		case EVEN_PARITY: ucsrc_value |= (1 << UPM1); break;
		case ODD_PARITY:  ucsrc_value |= (1 << UPM1) | (1 << UPM0); break;
		default: break;
	}

	switch (Config_Ptr->bit_data)
	{
		case SIX_BITS:   ucsrc_value |= (1 << UCSZ0); break;
		case SEVEN_BITS: ucsrc_value |= (1 << UCSZ1); break;
		case EIGHT_BITS: ucsrc_value |= (1 << UCSZ1) | (1 << UCSZ0); break;
		case NINE_BITS:  ucsrc_value |= (1 << UCSZ1) | (1 << UCSZ0);
		                 UCSRB |= (1 << UCSZ2); break;
		default: break;
	}

	if (Config_Ptr->stop_bit == TWO_STOP_BITS)
	{
		ucsrc_value |= (1 << USBS);
	}

	UCSRC = ucsrc_value;		/* 8N1 comes out as 0x86 */

	/* Baud rate. UBRRH must be written after UCSRC, without URSEL set. */
	ubrr_value = (uint16)(((F_CPU) / ((Config_Ptr->baud_rate) * 8UL)) - 1);
	UBRRH = (uint8)(ubrr_value >> 8);
	UBRRL = (uint8)ubrr_value;
}

/*
 * Description :
 * Functional responsible for send byte to another UART device.
 */
void UART_sendByte(const uint8 data)
{
	/*
	 * UDRE flag is set when the Tx buffer (UDR) is empty and ready for
	 * transmitting a new byte so wait until this flag is set to one
	 */
	while(BIT_IS_CLEAR(UCSRA,UDRE)){}

	/*
	 * Put the required data in the UDR register and it also clear the UDRE flag as
	 * the UDR register is not empty now
	 */
	UDR = data;

	/************************* Another Method *************************
	UDR = data;
	while(BIT_IS_CLEAR(UCSRA,TXC)){} // Wait until the transmission is complete TXC = 1
	SET_BIT(UCSRA,TXC); // Clear the TXC flag
	 *******************************************************************/
}

/*
 * Description :
 * Functional responsible for receive byte from another UART device.
 */
uint8 UART_receiveByte(void)
{
	/* RXC flag is set when the UART receive data so wait until this flag is set to one */
	while(BIT_IS_CLEAR(UCSRA,RXC)){}

	/*
	 * Read the received data from the Rx buffer (UDR)
	 * The RXC flag will be cleared after read the data
	 */
	return UDR;
}

/*
 * Description :
 * Send the required string through UART to the other UART device.
 */
void UART_sendString(const uint8 *Str)
{
	uint8 i = 0;

	/* Send the whole string */
	while(Str[i] != '\0')
	{
		UART_sendByte(Str[i]);
		i++;
	}
	/************************* Another Method *************************
	while(*Str != '\0')
	{
		UART_sendByte(*Str);
		Str++;
	}		
	 *******************************************************************/
}

/*
 * Description :
 * Receive the required string until the '#' symbol through UART from the other UART device.
 */
void UART_receiveString(uint8 *Str)
{
	uint8 i = 0;

	/* Receive the first byte */
	Str[i] = UART_receiveByte();

	/* Receive the whole string until the '#' */
	while(Str[i] != '#')
	{
		i++;
		Str[i] = UART_receiveByte();
	}

	/* After receiving the whole string plus the '#', replace the '#' with '\0' */
	Str[i] = '\0';
}

uint8 UART_dataReady(void)
{
    return (BIT_IS_SET(UCSRA, RXC)) ? 1 : 0;
}

