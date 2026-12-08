/******************************************************************************
 *
 * Module: TWI(I2C)
 *
 * File Name: twi.h
 *
 * Description: Source file for the TWI(I2C) AVR driver
 *
 * Author: Mohamed Tarek
 *
 *******************************************************************************/

#include "twi.h"
#include "common_macros.h"
#include <avr/io.h>

//void TWI_init(void)

void TWI_init(const TWI_ConfigType * Config_Ptr)
{
	/* Bit Rate: 400.000 kbps using zero pre-scaler TWPS=00 and F_CPU=8Mhz */
	
	switch(Config_Ptr->bit_rate)
	{
	 case NORMAL_MODE:

		TWSR = 0x00;
		TWBR=32;

		break;

	case FAST_MODE:
		TWSR = 0x00;
		TWBR=2;
		break;

	}
	/*TWBR = 0x02;
	TWSR = 0x00;*/

	/* Two Wire Bus address my address if any master device want to call me: 0x1 (used in case this MC is a slave device)
       General Call Recognition: Off */
	TWAR = (Config_Ptr->address << 1); // TWAR stores address in bits 7:1

	TWCR = (1<<TWEN); /* enable TWI */
}


/* A TWI transfer that stalls (no EEPROM fitted, no pull-ups, a shorted bus)
 * used to hang the whole control ECU forever, which looked like the HMI
 * freezing on any menu key. Every wait is now bounded and releases the bus. */
static uint8 TWI_waitForFlag(void)
{
	uint16 timeout = 30000;

	while (BIT_IS_CLEAR(TWCR, TWINT))
	{
		if (--timeout == 0)
		{
			TWCR = (1 << TWINT) | (1 << TWSTO) | (1 << TWEN);
			return 0;
		}
	}
	return 1;
}

void TWI_start(void)
{
	/*
	 * Clear the TWINT flag before sending the start bit TWINT=1
	 * send the start bit by TWSTA=1
	 * Enable TWI Module TWEN=1 
	 */
	TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);

	/* Wait for TWINT flag set in TWCR Register (start bit is send successfully) */
	TWI_waitForFlag();
}

void TWI_stop(void)
{
	/*
	 * Clear the TWINT flag before sending the stop bit TWINT=1
	 * send the stop bit by TWSTO=1
	 * Enable TWI Module TWEN=1 
	 */
	TWCR = (1 << TWINT) | (1 << TWSTO) | (1 << TWEN);
}

void TWI_writeByte(uint8 data)
{
	/* Put data On TWI data Register */
	TWDR = data;
	/*
	 * Clear the TWINT flag before sending the data TWINT=1
	 * Enable TWI Module TWEN=1 
	 */ 
	TWCR = (1 << TWINT) | (1 << TWEN);
	/* Wait for TWINT flag set in TWCR Register(data is send successfully) */
	TWI_waitForFlag();
}

uint8 TWI_readByteWithACK(void)
{
	/* 
	 * Clear the TWINT flag before reading the data TWINT=1
	 * Enable sending ACK after reading or receiving data TWEA=1
	 * Enable TWI Module TWEN=1 
	 */ 
	TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWEA);
	/* Wait for TWINT flag set in TWCR Register (data received successfully) */
	if (!TWI_waitForFlag()) { return 0xFF; }
	/* Read Data */
	return TWDR;
}

uint8 TWI_readByteWithNACK(void)
{
	/* 
	 * Clear the TWINT flag before reading the data TWINT=1
	 * Enable TWI Module TWEN=1 
	 */
	TWCR = (1 << TWINT) | (1 << TWEN);
	/* Wait for TWINT flag set in TWCR Register (data received successfully) */
	if (!TWI_waitForFlag()) { return 0xFF; }
	/* Read Data */
	return TWDR;
}

uint8 TWI_getStatus(void)
{
	uint8 status;
	/* masking to eliminate first 3 bits and get the last 5 bits (status bits) */
	status = TWSR & 0xF8;
	return status;
}
