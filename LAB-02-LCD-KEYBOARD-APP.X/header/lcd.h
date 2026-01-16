/* 
 * File:   lcd.h
 * Author: psjun
 *
 * Created on 12 de Dezembro de 2025, 17:41
 */

#ifndef _LCD_H_
#define _LCD_H_

#include <stdint.h>

void lcd_init(void);
void lcd_clear(void);
void lcd_cmd(uint8_t cmd);
void lcd_data(uint8_t data);
void lcd_puts(const char *s, uint8_t row, uint8_t col);
void lcd_goto(uint8_t row, uint8_t col);

#endif

