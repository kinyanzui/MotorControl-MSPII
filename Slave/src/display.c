#include <stdlib.h>
#include <string.h>
#include "display.h"
#include "lcd.h"

static void row(uint8_t r, const char *s) { LCD_stringBox(s, r, 0, 16); }

void DISP_idle(void)
{
	row(0, "Waiting for");
	row(1, "command...");
}

void DISP_estop(void)
{
	LCD_cmd(DISPLAY_ON_CURSOR_OFF);
	row(0, "Emergency!");
	row(1, "Stop!");
}

/*   M-Speed->120 RPM
 *   Cur: 118 RPM      */
void DISP_speed(int16_t target, int16_t current)
{
	char b[32], n[12];
	strcpy(b, "M-Speed->"); itoa(target, n, 10); strcat(b, n); strcat(b, " RPM");
	row(0, b);
	strcpy(b, "Cur: ");     itoa(current, n, 10); strcat(b, n); strcat(b, " RPM");
	row(1, b);
}

/*   M-Pos->5 REV
 *   Cur: 3.4 REV      (revs turned since the command, one decimal) */
void DISP_pos(int16_t target, int32_t tenths)
{
	char b[32], n[16];
	strcpy(b, "M-Pos->"); itoa(target, n, 10); strcat(b, n); strcat(b, " REV");
	row(0, b);

	strcpy(b, "Cur: ");
	if (tenths < 0) { strcat(b, "-"); tenths = -tenths; }
	ltoa(tenths / 10, n, 10); strcat(b, n);
	strcat(b, ".");
	ltoa(tenths % 10, n, 10); strcat(b, n);
	strcat(b, " REV");
	row(1, b);
}
