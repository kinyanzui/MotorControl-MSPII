#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/twi.h>
#include <util/atomic.h>
#include "i2c.h"
#include "motor.h"
#include "protocol.h"

volatile uint8_t g_estop = 0;

static uint8_t rx[FRAME_LEN];
static uint8_t idx = 0;

static volatile uint8_t  newCmd = 0;
static volatile uint8_t  pendCmd = 0;
static volatile int16_t  pendVal = 0;

#define TWI_ARM ((1 << TWEN) | (1 << TWIE) | (1 << TWEA) | (1 << TWINT))

void I2C_init(uint8_t address7)
{
	TWAR = address7 << 1;
	TWCR = TWI_ARM;
}

ISR(TWI_vect)
{
	switch (TW_STATUS) {
	case TW_SR_SLA_ACK:                 /* addressed, write */
	case TW_SR_ARB_LOST_SLA_ACK:
		idx = 0;
		break;

	case TW_SR_DATA_ACK:                /* data byte received */
	case TW_SR_DATA_NACK:
		if (idx < FRAME_LEN) rx[idx++] = TWDR;
		break;

	case TW_SR_STOP:                    /* STOP or repeated START: frame finished */
		if (idx == FRAME_LEN) {
			int16_t v = (int16_t)((uint16_t)rx[1] | ((uint16_t)rx[2] << 8));
			if (rx[0] == CMD_EMERGENCY) {
				g_estop = 1;            /* latch + cut the motor right here */
				MOT_stop();
			} else if (!g_estop) {
				pendCmd = rx[0];
				pendVal = v;
				newCmd = 1;
			}
		}
		idx = 0;
		break;

	default:
		break;
	}
	TWCR = TWI_ARM;
}

uint8_t I2C_get(uint8_t *cmd, int16_t *value)
{
	uint8_t got = 0;
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
		if (newCmd) {
			*cmd = pendCmd;
			*value = pendVal;
			newCmd = 0;
			got = 1;
		}
	}
	return got;
}
