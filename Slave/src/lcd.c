#include "lcd.h"
#include <stdlib.h>
#include <util/delay.h>
#include <avr/io.h>
// #include <stdio.h>

void latchData(){
	LCD_PORT1 |= LCD_EN;
	_delay_us(1);
	LCD_PORT1 &= ~LCD_EN;
}

void LCD_load(unsigned char data){
	LCD_PORT &= ~LCD_DATA; // Clear
	LCD_PORT |= data >> 4; // Set
	latchData();
	_delay_us(200);
	LCD_PORT &= ~LCD_DATA; // Clear
	LCD_PORT |= (data & 0x0F); // Set
	latchData();
}

void LCD_write(unsigned char data){
	// Intepret as data
	LCD_PORT1 |= LCD_RS;
	LCD_load(data);
	_delay_us(50); // Delay between writes
}

void LCD_cmd(unsigned char cmd){
 	// Intepret as command
	LCD_PORT1 &= ~LCD_RS;
	LCD_load(cmd);
	// Wait for command to finish
	_delay_ms(2);
}

void LCD_custom_write(unsigned char* custom){
	// Set CGRAM Address
	LCD_cmd(CGRAM);
	for(int i = 0; i < 8;i++)
		LCD_write(custom[i]);
	LCD_cmd(CGRAM);
}

void LCD_init(){
	LCD_DDR |= LCD_DATA;
	LCD_DDR1 |= LCD_EN | LCD_RS;
	_delay_ms(20); // Power on delay.
	LCD_cmd(HOME);
	LCD_cmd(TWO_LINE_4_BIT);
	LCD_cmd(DISPLAY_ON_CURSOR_BLINK);
	LCD_cmd(CURSOR_RIGHT);
	LCD_cmd(CLEAR);
}

void LCD_clear(){
	LCD_cmd(CLEAR);
	LCD_cmd(HOME);
}


void LCD_string(const char* string){
	for(int i = 0; string[i]!=0; i++){
		LCD_write(string[i]);
	}
}

void LCD_move(char row, char col){
	if (row == 0) LCD_cmd(ROW0 | (col & 0x0F));
	if (row == 1) LCD_cmd(ROW1 | (col & 0x0F));
}
void LCD_stringHere(const char* string, char row, char col){
	LCD_move(row,col);
	LCD_string(string);
}
void textPad(const char* text, char* buffer, uint8_t length){
	uint8_t i = 0;
    while (i < length && text[i]) { buffer[i] = text[i]; i++; }
    while (i < length) buffer[i++] = ' ';
    buffer[i] = 0;
}

void LCD_int(int number){
	char string[17];
	itoa(number,string,10);
	LCD_string(string);
}
void LCD_intHere(int number, char row, char col){
	LCD_move(row,col);
	LCD_int(number);
}

void LCD_clearToRight(char row,char col){
	LCD_move(row,col);
	char space[17];
	textPad("",space,16-col);
	LCD_string(space);
	LCD_move(row,col);
}

void LCD_stringBox(const char* string, char row, char col, uint8_t length){
	char buffer[17];
	textPad(string,buffer,length);
	LCD_stringHere(buffer,row,col);
}

void LCD_intBox(int number, char row, char col, uint8_t length){
	char space[17],space1[17];
	itoa(number,space,10);
	textPad(space,space1,length);
	LCD_stringHere(space1,row,col);
}

