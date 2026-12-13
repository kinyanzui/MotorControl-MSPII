#include <avr/io.h>
#include <avr/interrupt.h>
#include "lcd.h"
#include "keypad.h"
#include "handler.h"
#include "i2c.h"

/* The keypad ISR only records the key. All LCD and I2C work happens in
 * main(), so the ISR can never corrupt a transfer in progress. */
#define QSIZE 8
static volatile char    queue[QSIZE];
static volatile uint8_t qHead = 0, qTail = 0;
static volatile uint8_t emergency = 0;

ISR(INT2_vect)
{
	char key = KEY_mappings[KEY_read()];

	if (key == KEY_EMERGENCY) {
		emergency = 1;
		return;
	}
	uint8_t next = (qHead + 1) % QSIZE;
	if (next != qTail) {
		queue[qHead] = key;
		qHead = next;
	}
}

int main(void)
{
	LCD_init();
	KEY_init();
	I2C_init();
	UI_init();
	sei();

	for (;;) {
		if (emergency) {
			emergency = 0;
			cli(); qTail = qHead; sei();      /* drop any queued keys */
			handleEmergency();
		}
		if (qTail != qHead) {
			char key = queue[qTail];
			qTail = (qTail + 1) % QSIZE;
			handleKey(key);
		}
	}
}
