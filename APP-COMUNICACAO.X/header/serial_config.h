/* 
 * File:   lcd.h
 * Author: psjun
 */

#ifndef _SERIAL_CONFIG_H    /* Guard against multiple inclusion */
#define _SERIAL_CONFIG_H

/* ================= CONFIG ================= */
#pragma config POSCMOD = HS, FNOSC = PRIPLL
#pragma config FPLLIDIV = DIV_2, FPLLMUL = MUL_20, FPLLODIV = DIV_1
#pragma config FPBDIV = DIV_2, FWDTEN = OFF, CP = OFF, BWP = OFF
#pragma config ICESEL = ICS_PGx2

/* ================= PROTOCOLO ================= */
#define PREAMBLE   0xAA
#define MAX_RETRY  5

// Transmissor (TX) fixo
#define CLOCK_TX_OUT LATEbits.LATE0
#define DATA_TX_OUT  LATEbits.LATE1
#define CLOCK_TX_TRIS TRISEbits.TRISE0
#define DATA_TX_TRIS  TRISEbits.TRISE1

// Receptor (RX) fixo
#define CLOCK_RX_IN  PORTEbits.RE2
#define DATA_RX_IN   PORTEbits.RE3
#define CLOCK_RX_TRIS TRISEbits.TRISE2
#define DATA_RX_TRIS  TRISEbits.TRISE3

#endif /* _EXAMPLE_FILE_NAME_H */
