#include "keypad.h"
#include <avr/interrupt.h>
const unsigned char KEY_mappings[16] = {
	'E', '0', '=', '+',
	'1', '2', '3', '-',
	'4', '5', '6', 'x',
	'7', '8', '9', '/'
};

void KEY_init(void){
	KEY_DDR &= 0x0F;                 // PA4-PA7 inputs
	KEY_INT_DDR &= ~KEY_INT_PIN;     // data-available pin as input

	// Select the edge first, then clear any stale flag, then enable
	// (ISC2 must not be changed while INT2 is enabled).
	if (KEY_INT == (1 << INT0))
		MCUCR |= (1 << ISC01) | (1 << ISC00);    // Rising edge
	else if (KEY_INT == (1 << INT1))
		MCUCR |= (1 << ISC11) | (1 << ISC10);
	else if (KEY_INT == (1 << INT2))
		MCUCSR |= (1 << ISC2);

	GIFR |= KEY_INT;
	GICR |= KEY_INT;
}

uint8_t KEY_read(void){
	return (KEY_PIN & 0xF0) >> 4;
}
