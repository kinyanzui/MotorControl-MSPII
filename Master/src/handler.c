#include <stdint.h>
#include <util/delay.h>
#include "lcd.h"
#include "keypad.h"
#include "handler.h"
#include "protocol.h"

#define MAX_DIGITS 3
#define M_SPEED 0
#define M_POS   1

static const char *const modeName[2] = { "M-Speed", "M-Pos" };
static const char *const label[2]    = { "Speed: ", "Pos: " };
static const char *const unit[2]     = { " RPM",    " REV"   };
static const uint8_t labelLen[2]     = { 7, 5 };

static uint8_t mode = M_SPEED;
static char    digits[MAX_DIGITS];
static uint8_t len  = 0;
static uint8_t sent = 0;     /* value already sent: next digit starts a new entry */

/*   Mode: M-Speed          Mode: M-Pos
 *   Speed: _ _ _ RPM       Pos: ___ REV      (as in the brief) */
static void redraw(void)
{
	LCD_cmd(DISPLAY_ON_CURSOR_OFF);
	LCD_stringHere("Mode: ", 0, 0);
	LCD_stringBox(modeName[mode], 0, 6, 10);

	LCD_stringHere(label[mode], 1, 0);
	for (uint8_t i = 0; i < MAX_DIGITS; i++)
		LCD_write(i < len ? digits[i] : '_');
	LCD_stringBox(unit[mode], 1, labelLen[mode] + MAX_DIGITS,
	              16 - labelLen[mode] - MAX_DIGITS);

	if (len < MAX_DIGITS) {
		LCD_move(1, labelLen[mode] + len);
		LCD_cmd(DISPLAY_ON_CURSOR_BLINK);
	}
}

void UI_init(void)
{
	redraw();
}

static void startNewEntryIfSent(void)
{
	if (sent) { len = 0; sent = 0; }
}

void handleKey(char c)
{
	switch (c) {
	case KEY_MODE:
		mode ^= 1;
		len = 0; sent = 0;
		redraw();
		return;

	case KEY_BACKSPACE:
		startNewEntryIfSent();
		if (len) len--;
		redraw();
		return;

	case KEY_ENTER: {
		if (len == 0) return;
		int16_t value = 0;
		for (uint8_t i = 0; i < len; i++)
			value = value * 10 + (digits[i] - '0');

		if (sendSlave(mode == M_SPEED ? CMD_SPEED : CMD_POSITION, value)) {
			sent = 1;
			LCD_cmd(DISPLAY_ON_CURSOR_OFF);
		} else {
			LCD_cmd(DISPLAY_ON_CURSOR_OFF);
			LCD_stringBox("MCU2 not found!", 0, 0, 16);
			LCD_stringBox("Code:", 1, 0, 16);
			LCD_intHere(i2cError, 1, 6);
			_delay_ms(4000);
			redraw();
		}
		return;
	}

	default:
		if (c >= '0' && c <= '9') {
			startNewEntryIfSent();
			if (len < MAX_DIGITS) {
				digits[len++] = c;
				redraw();
			}
		}
	}
}

void handleEmergency(void)
{
	LCD_cmd(DISPLAY_ON_CURSOR_OFF);
	LCD_stringBox("Emergency!", 0, 0, 16);
	LCD_stringBox("Sending stop...", 1, 0, 16);

	/* Keep trying: the stop must get through. */
	for (uint8_t i = 0; i < 200; i++) {
		if (sendSlave(CMD_EMERGENCY, 0)) break;
		_delay_ms(5);
	}
	LCD_stringBox("Stop!", 1, 0, 16);
	_delay_ms(1500);

	len = 0; sent = 0;
	redraw();
}
