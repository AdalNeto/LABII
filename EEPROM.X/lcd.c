/*
 * File:   lcd.c
 * Author: psjun
 *
 * Created on 12 de Dezembro de 2025, 17:43
 */

/******************************************************************************
 * Software License Agreement
 *
 * Copyright © 2011 Microchip Technology Inc.  All rights reserved.
 * Microchip licenses to you the right to use, modify, copy and distribute
 * Software only when embedded on a Microchip microcontroller or digital
 * signal controller, which is integrated into your product or third party
 * product (pursuant to the sublicense terms in the accompanying license
 * agreement).
 *
 * You should refer to the license agreement accompanying this Software
 * for additional information regarding your rights and obligations.
 *
 * SOFTWARE AND DOCUMENTATION ARE PROVIDED Ã¬AS ISÃ® WITHOUT WARRANTY OF ANY
 * KIND, EITHER EXPRESS OR IMPLIED, INCLUDING WITHOUT LIMITATION, ANY WARRANTY
 * OF MERCHANTABILITY, TITLE, NON-INFRINGEMENT AND FITNESS FOR A PARTICULAR
 * PURPOSE. IN NO EVENT SHALL MICROCHIP OR ITS LICENSORS BE LIABLE OR
 * OBLIGATED UNDER CONTRACT, NEGLIGENCE, STRICT LIABILITY, CONTRIBUTION,
 * BREACH OF WARRANTY, OR OTHER LEGAL EQUITABLE THEORY ANY DIRECT OR INDIRECT
 * DAMAGES OR EXPENSES INCLUDING BUT NOT LIMITED TO ANY INCIDENTAL, SPECIAL,
 * INDIRECT, PUNITIVE OR CONSEQUENTIAL DAMAGES, LOST PROFITS OR LOST DATA,
 * COST OF PROCUREMENT OF SUBSTITUTE GOODS, TECHNOLOGY, SERVICES, OR ANY
 * CLAIMS BY THIRD PARTIES (INCLUDING BUT NOT LIMITED TO ANY DEFENSE THEREOF),
 * OR OTHER SIMILAR COSTS.
 *
 *****************************************************************************/


#include "lcd.h"
#include "lcd_config.h"
#include <xc.h>

// ---------------------------------
// Atrasos
// ---------------------------------
// Ajustado para 80MHz: us * 10 (aproximadamente 1us)
static void delay_us(unsigned int us)
{
    for(unsigned int i=0; i < us * 10; i++)
        asm("nop");
}

// Ajustado para 80MHz: ms * 8000 (aproximadamente 1ms)
static void delay_ms(unsigned int ms)
{
    for(unsigned int i=0; i < ms * 8000; i++)
        asm("nop");
}

// ---------------------------------
// Pulso no Enable
// ---------------------------------
static void lcd_pulse(void)
{
    LCD_EN = 1;
    delay_us(5);
    LCD_EN = 0;
    delay_us(5);
}

// ---------------------------------
// Envio de comando
// ---------------------------------
void lcd_cmd(uint8_t cmd)
{
    LCD_RS = 0;
    LCD_RW = 0;
    LCD_DATA = cmd;
    lcd_pulse();
    delay_ms(2);
}

// ---------------------------------
// Envio de dado
// ---------------------------------
void lcd_data(uint8_t data)
{
    LCD_RS = 1;
    LCD_RW = 0;
    LCD_DATA = data;
    lcd_pulse();
    delay_us(60);
}

// ---------------------------------
// Limpar tela
// ---------------------------------
void lcd_clear(void)
{
    lcd_cmd(0x01);
    delay_ms(5);
}

// ---------------------------------
// Set cursor (endereço DDRAM do seu LCD)
// ---------------------------------
void lcd_goto(uint8_t row, uint8_t col)
{
    uint8_t addr = 0x80;

    if(row == 1) addr = 0x90;
    if(row == 2) addr = 0x88;
    if(row == 3) addr = 0x98;

    lcd_cmd(addr + col);
}

// ---------------------------------
// Escrever string com posição
// ---------------------------------
void lcd_puts(const char *s, uint8_t row, uint8_t col)
{
    lcd_goto(row, col);
    while(*s)
        lcd_data(*s++);
}

// ---------------------------------
// Inicialização
// ---------------------------------
void lcd_init(void)
{
    // CONFIGURA PORTAS
    LCD_TRIS_DATA = 0x00;  // PORTD saída
    LCD_TRIS_RS = 0;
    LCD_TRIS_RW = 0;
    LCD_TRIS_EN = 0;
    LCD_TRIS_RST = 0;
    LCD_TRIS_PSB = 0;

    // LCD no modo caractere
    LCD_PSB = 1;

    // Reset
    LCD_RST = 0;
    delay_ms(20);
    LCD_RST = 1;
    delay_ms(40);

    // Sequência de init
    lcd_cmd(0x30);
    delay_ms(5);
    lcd_cmd(0x30);
    delay_ms(5);
    lcd_cmd(0x0C);
    delay_ms(5);
    lcd_cmd(0x01);
    delay_ms(5);
    lcd_cmd(0x06);
    delay_ms(5);
}


