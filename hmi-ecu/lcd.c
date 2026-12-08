/******************************************************************************
 * Module: LCD  (I2C backpack variant)
 *
 * Drives a HD44780 display through a PCF8574 I2C backpack using 4-bit mode.
 * I2C is bit-banged on PC0 (SDA) and PC1 (SCL); the backpack's own pull-ups
 * are used, with the AVR internal pull-ups enabled as a backstop.
 *
 * PCF8574 pin map (the usual "LCD backpack" wiring):
 *   P0 = RS, P1 = RW, P2 = EN, P3 = backlight, P4..P7 = D4..D7
 *
 * Public API is identical to the parallel driver it replaces.
 *******************************************************************************/

#include <avr/io.h>
#include <stdlib.h>
#include <util/delay.h>
#include "common_macros.h"
#include "lcd.h"

#define LCD_SDA_BIT   PA0
#define LCD_SCL_BIT   PA1

static uint8_t sda_bit = LCD_SDA_BIT;
static uint8_t scl_bit = LCD_SCL_BIT;
#define LCD_BL        0x08
#define LCD_EN        0x04
#define LCD_RS        0x01

static uint8 lcd_address = 0x27;   /* resolved in LCD_init() */

/* ------------------------------ bit-banged I2C --------------------------- */

static void i2c_delay(void) { _delay_us(4); }

static void sda_low(void)  { PORTA &= (uint8)~(1 << sda_bit); DDRA |=  (1 << sda_bit); }
static void sda_high(void) { DDRA &= (uint8)~(1 << sda_bit); PORTA |= (1 << sda_bit); }
static void scl_low(void)  { PORTA &= (uint8)~(1 << scl_bit); DDRA |=  (1 << scl_bit); }
static void scl_high(void) { DDRA &= (uint8)~(1 << scl_bit); PORTA |= (1 << scl_bit); }

static void i2c_start(void)
{
	sda_high(); scl_high(); i2c_delay();
	sda_low();  i2c_delay();
	scl_low();  i2c_delay();
}

static void i2c_stop(void)
{
	sda_low();  i2c_delay();
	scl_high(); i2c_delay();
	sda_high(); i2c_delay();
}

static uint8 i2c_write(uint8 byte)
{
	uint8 i, nack;

	for (i = 0; i < 8; i++)
	{
		if (byte & 0x80) { sda_high(); } else { sda_low(); }
		i2c_delay();
		scl_high(); i2c_delay();
		scl_low();  i2c_delay();
		byte = (uint8)(byte << 1);
	}

	sda_high(); i2c_delay();
	scl_high(); i2c_delay();
	nack = (PINA & (1 << sda_bit)) ? 1 : 0;
	scl_low();  i2c_delay();

	return nack;
}

static uint8 i2c_probe(uint8 address)
{
	uint8 nack;

	i2c_start();
	nack = i2c_write((uint8)(address << 1));
	i2c_stop();

	return (nack == 0);
}

static void pcf_write(uint8 data)
{
	i2c_start();
	i2c_write((uint8)(lcd_address << 1));
	i2c_write(data);
	i2c_stop();
}

/* ------------------------------- HD44780 --------------------------------- */

static void lcd_write_nibble(uint8 nibble, uint8 is_data)
{
	uint8 value = (uint8)((nibble << 4) | LCD_BL | (is_data ? LCD_RS : 0));

	pcf_write((uint8)(value | LCD_EN));
	_delay_us(60);
	pcf_write((uint8)(value & (uint8)~LCD_EN));
	_delay_us(60);
}

static void lcd_send_raw(uint8 command, uint8 is_data)
{
	lcd_write_nibble((uint8)(command >> 4), is_data);
	lcd_write_nibble((uint8)(command & 0x0F), is_data);
}

static uint8_t lcd_find(void)
{
	uint8_t a;

	if (i2c_probe(0x27)) return 0x27;
	if (i2c_probe(0x3F)) return 0x3F;

	for (a = 0x20; a <= 0x3F; a++)
	{
		if (i2c_probe(a)) return a;
	}

	return 0;
}

/* ------------------------------ public API ------------------------------- */

void LCD_init(void)
{
	uint8 address;

	sda_bit = LCD_SDA_BIT;
	scl_bit = LCD_SCL_BIT;

	/* both data lines as inputs with pull-ups to start */
	DDRA  &= (uint8)~((1 << sda_bit) | (1 << scl_bit));
	PORTA |= (uint8)((1 << sda_bit) | (1 << scl_bit));
	_delay_ms(40);

	/* find the backpack; the two data wires may be in either order */
	address = lcd_find();
	if (address == 0)
	{
		uint8_t t = sda_bit; sda_bit = scl_bit; scl_bit = t;
		address = lcd_find();
		if (address == 0)
		{
			t = sda_bit; sda_bit = scl_bit; scl_bit = t;
		}
	}
	if (address != 0)
	{
		lcd_address = address;
	}

	pcf_write(LCD_BL);
	_delay_ms(50);

	/* force the interface into 4-bit mode */
	lcd_write_nibble(0x03, 0); _delay_ms(5);
	lcd_write_nibble(0x03, 0); _delay_ms(5);
	lcd_write_nibble(0x03, 0); _delay_ms(1);
	lcd_write_nibble(0x02, 0); _delay_ms(1);

	lcd_send_raw(LCD_TWO_LINES_FOUR_BITS_MODE, 0); /* 4-bit, 2+ lines, 5x8 */
	_delay_ms(1);
	lcd_send_raw(LCD_CURSOR_OFF, 0);
	_delay_ms(1);
	lcd_send_raw(0x06, 0);                          /* entry mode, no shift */
	_delay_ms(1);
	lcd_send_raw(LCD_CLEAR_COMMAND, 0);
	_delay_ms(3);
}

void LCD_sendCommand(uint8 command)
{
	lcd_send_raw(command, 0);
	_delay_us(60);
}

void LCD_displayCharacter(uint8 data)
{
	lcd_send_raw(data, 1);
	_delay_us(60);
}

void LCD_displayString(const char *Str)
{
	uint8 i = 0;

	while (Str[i] != '\0')
	{
		LCD_displayCharacter(Str[i]);
		i++;
	}
}

void LCD_moveCursor(uint8 row, uint8 col)
{
	uint8 lcd_memory_address;

	switch (row)
	{
		case 0:  lcd_memory_address = (uint8)(col);         break;
		case 1:  lcd_memory_address = (uint8)(col + 0x40);  break;
		case 2:  lcd_memory_address = (uint8)(col + 0x10);  break;
		case 3:  lcd_memory_address = (uint8)(col + 0x50);  break;
		default: lcd_memory_address = (uint8)(col);         break;
	}

	LCD_sendCommand((uint8)(lcd_memory_address | LCD_SET_CURSOR_LOCATION));
}

void LCD_displayStringRowColumn(uint8 row, uint8 col, const char *Str)
{
	LCD_moveCursor(row, col);
	LCD_displayString(Str);
}

void LCD_intgerToString(int data)
{
	char buff[16];

	itoa(data, buff, 10);
	LCD_displayString(buff);
}

void LCD_clearScreen(void)
{
	LCD_sendCommand(LCD_CLEAR_COMMAND);
	_delay_ms(2);
}
