#include "motor.h"
#include "pwm.h"
#include <avr/interrupt.h>
#include <util/atomic.h>

static volatile int32_t position = 0;
static volatile uint8_t prevAB = 0;

/* Quadrature state table, index = (previous AB << 2) | current AB.
 * Invalid transitions (a missed edge) give 0. */
static const int8_t qem[16] = {
	 0,  1, -1,  0,
	-1,  0,  0,  1,
	 1,  0,  0, -1,
	 0, -1,  1,  0
};

void MOT_init(void)
{
	CHANNEL_DDR &= ~(CHANNEL_A | CHANNEL_B);
	IN_DDR  |= IN1 | IN2;
	IN_PORT &= ~(IN1 | IN2);

	prevAB = (CHANNEL_PIN >> 2) & 0x03;

	MCUCR |= (1 << ISC00) | (1 << ISC10);   /* any change on INT0 and INT1 */
	GIFR  |= (1 << INTF0) | (1 << INTF1);
	GICR  |= (1 << INT0)  | (1 << INT1);
}

static inline void encoderUpdate(void)
{
	uint8_t cur = (CHANNEL_PIN >> 2) & 0x03;
	position += ENC_SIGN * qem[(prevAB << 2) | cur];
	prevAB = cur;
}
ISR(INT0_vect) { encoderUpdate(); }
ISR(INT1_vect) { encoderUpdate(); }

int32_t MOT_position(void)
{
	int32_t p;
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { p = position; }
	return p;
}

void MOT_forward(void) { IN_PORT = (IN_PORT & ~(IN1 | IN2)) | IN1; }
void MOT_reverse(void) { IN_PORT = (IN_PORT & ~(IN1 | IN2)) | IN2; }
void MOT_stop(void)    { IN_PORT &= ~(IN1 | IN2); PWM_set(0); }
