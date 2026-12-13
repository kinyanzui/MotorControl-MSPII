#include <avr/io.h>
#include <util/twi.h>
#include "handler.h"
#include "i2c.h"
#include "protocol.h"

#define SLAVE_W (SLAVE_ADDR << 1)

uint8_t i2cError;    /* TWI status of the last failure, 255 = timed out */

/* One 3-byte frame: command, value low byte, value high byte. */
uint8_t sendSlave(uint8_t command, int16_t data)
{
	uint8_t ok = I2C_start(SLAVE_W);
	if (ok) {
		ok = I2C_write(command)
		  && I2C_write((uint8_t)(data & 0xFF))
		  && I2C_write((uint8_t)((uint16_t)data >> 8));
	}
	if (!ok)
		i2cError = (TWCR & (1 << TWINT)) ? TW_STATUS : 255;
	I2C_stop();
	return ok;
}
