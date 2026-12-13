#ifndef HANDLER_H
#define HANDLER_H
#include <stdint.h>

void UI_init(void);                 /* draw the first screen */
void handleKey(char key);           /* mode / digit / backspace / enter */
void handleEmergency(void);         /* send stop to MCU2 and show the alert */

uint8_t sendSlave(uint8_t command, int16_t data);   /* 1 = delivered, 0 = failed */
extern uint8_t i2cError;
#endif
