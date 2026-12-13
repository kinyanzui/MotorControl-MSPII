#ifndef KEYPAD
#define KEYPAD
#include <avr/io.h>

void KEY_init(void);
uint8_t KEY_read(void);

// Interrupt
// Change the ISR routine as well.
// Not just here.
#define KEY_INT_PIN (1 << PB2)
#define KEY_INT (1 << INT2)
#define KEY_INT_PORT PORTB
#define KEY_INT_DDR DDRB

// Data
// Assumes top 4 pins (PA4-PA7) are the MM74C922 outputs
#define KEY_DDR DDRA
#define KEY_PORT PORTA
#define KEY_PIN PINA

extern const unsigned char KEY_mappings[16];

#define KEY_MODE '+'
#define KEY_ENTER 'E'          /* the ON/C key, as required by the brief */
#define KEY_BACKSPACE '-'
#define KEY_EMERGENCY 'x'

#endif
