#include <avr/io.h>
#include <util/twi.h>
#include "i2c.h"

#define I2C_TIMEOUT 30000U

/* Wait for TWINT, but give up eventually so a missing slave can never hang the MCU. */
static uint8_t wait(void)
{
	uint16_t t = I2C_TIMEOUT;
	while (!(TWCR & (1 << TWINT)))
		if (--t == 0) return I2C_ERR;
	return I2C_OK;
}

void I2C_init(void)
{
	TWSR = 0;                                   /* prescaler = 1 */
	TWBR = ((F_CPU / I2C_SCL_HZ) - 16) / 2;     /* 100 kHz -> 32 at 8 MHz */
	TWCR = (1 << TWEN);
}

uint8_t I2C_start(uint8_t address_byte)
{
	TWCR = (1 << TWSTA) | (1 << TWEN) | (1 << TWINT);
	if (!wait()) return I2C_ERR;
	if (TW_STATUS != TW_START && TW_STATUS != TW_REP_START) return I2C_ERR;

	TWDR = address_byte;
	TWCR = (1 << TWEN) | (1 << TWINT);
	if (!wait()) return I2C_ERR;
	return (TW_STATUS == TW_MT_SLA_ACK) ? I2C_OK : I2C_ERR;
}

void I2C_stop(void)
{
	uint16_t t = I2C_TIMEOUT;
	TWCR = (1 << TWSTO) | (1 << TWINT) | (1 << TWEN);
	while ((TWCR & (1 << TWSTO)) && --t);
}

uint8_t I2C_write(uint8_t data)
{
	TWDR = data;
	TWCR = (1 << TWEN) | (1 << TWINT);
	if (!wait()) return I2C_ERR;
	return (TW_STATUS == TW_MT_DATA_ACK) ? I2C_OK : I2C_ERR;
}
