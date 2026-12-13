#include <avr/io.h>
#include "pwm.h"

void PWM_init(void)
{
	TCCR0 = (1 << WGM00) | (1 << WGM01)   /* Fast PWM */
	      | (1 << COM01)                  /* Non-inverting on OC0 */
	      | (1 << CS01);                  /* clk/8 -> 8 MHz/8/256 = 3.9 kHz */
	OCR0 = 0;
	DDRB |= (1 << PB3);
}

void PWM_set(uint8_t duty)
{
	OCR0 = duty;
}
