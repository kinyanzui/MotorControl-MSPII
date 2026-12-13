#ifndef LCD
#define LCD

// MCU2 LCD: D4-D7 on PA0-PA3, RS on PA4, EN on PA5, RW grounded.
// Assumes 4 bit mode.
// Assumes pins 0-3 are data pins
// Read/Write pin is grounded for permanent write mode.
#define LCD_DDR DDRA
#define LCD_PORT PORTA 
#define LCD_DATA 0x0F
					  
#define LCD_DDR1 DDRA
#define LCD_PORT1 PORTA
#define LCD_RS (1 << PA4)
#define LCD_EN (1 << PA5)

void LCD_init();
void LCD_string(const char* string);
void LCD_move(char row, char col);
void LCD_cmd(unsigned char cmd);
void LCD_custom_write(unsigned char* custom);
void LCD_write(unsigned char data);
void LCD_stringHere(const char* string, char row, char col);
void LCD_clearToRight(char row, char col);

void LCD_int(int number);
void LCD_intHere(int number, char row, char col);

#include <avr/io.h>
void LCD_intBox(int number, char row, char col, uint8_t length);
void LCD_stringBox(const char* string, char row, char col, uint8_t length);

// Commands
//Clear the display screen
#define CLEAR 0x01

// Return display to its home position
#define HOME 0x02

// Automatically shift after write
#define CURSOR_LEFT 0x04 
#define CURSOR_RIGHT 0x06

#define DISPLAY_RIGHT 0x05
#define DISPLAY_LEFT 0x07
#define DISPLAY_OFF_CURSOR_OFF 0x08
#define DISPLAY_OFF_CURSOR_ON 0x0A
#define DISPLAY_ON_CURSOR_OFF 0x0C
#define DISPLAY_ON_CURSOR_NBLINK 0x0E
#define DISPLAY_ON_CURSOR_BLINK 0x0F

#define CURSOR_SHIFT_LEFT 0x10
#define CURSOR_SHIFT_RIGHT 0x14

#define ENTIRE_DISPLAY_LEFT 0x18
#define ENTIRE_DISPLAY_LEFT 0x18
#define ENTIRE_DISPLAY_RIGHT 0x1C

#define ROW0 0x80
#define ROW1 0xC0

#define TWO_LINE_8_BIT 0x38
#define TWO_LINE_4_BIT 0x28

#define ONE_LINE_8_BIT 0x30
#define ONE_LINE_4_BIT 0x20

#define CGRAM 0x40
/* Black magic. 
 * A position from 0-15 moves the cursor there.
 * It can be or'd with a row move command. 
 */

#endif
