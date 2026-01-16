/* 
 * File:   lcd.h
 * Author: psjun
 *
 * Created on 12 de Dezembro de 2025, 17:38
 */

#ifndef _LCD_CONFIG_H_
#define _LCD_CONFIG_H_

#include <xc.h>

#define LCD_RS      LATBbits.LATB4
#define LCD_RW      LATBbits.LATB5
#define LCD_EN      LATBbits.LATB6
#define LCD_RST     LATBbits.LATB7
#define LCD_PSB     LATBbits.LATB2

#define LCD_TRIS_RS TRISBbits.TRISB4
#define LCD_TRIS_RW TRISBbits.TRISB5
#define LCD_TRIS_EN TRISBbits.TRISB6
#define LCD_TRIS_RST TRISBbits.TRISB7
#define LCD_TRIS_PSB TRISBbits.TRISB2

// Barramento de 8 bits (RD0..RD7)
#define LCD_DATA      LATD
#define LCD_TRIS_DATA TRISD

#endif

