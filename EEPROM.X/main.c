// DEVCFG3
#pragma config USERID = 0xFFFF          // Enter Hexadecimal value (Enter Hexadecimal value)
#pragma config FSRSSEL = PRIORITY_7     // SRS Select (SRS Priority 7)
#pragma config FMIIEN = ON              // Ethernet RMII/MII Enable (MII Enabled)
#pragma config FETHIO = ON              // Ethernet I/O Pin Select (Default Ethernet I/O)
#pragma config FCANIO = ON              // CAN I/O Pin Select (Default CAN I/O)
#pragma config FUSBIDIO = ON            // USB USID Selection (Controlled by the USB Module)
#pragma config FVBUSONIO = ON           // USB VBUS ON Selection (Controlled by USB Module)

// DEVCFG2
#pragma config FPLLIDIV = DIV_1         // PLL Input Divider (1x Divider)
#pragma config FPLLMUL = MUL_20         // PLL Multiplier (20x Multiplier)
#pragma config UPLLIDIV = DIV_12        // USB PLL Input Divider (12x Divider)
#pragma config UPLLEN = OFF             // USB PLL Enable (Disabled and Bypassed)
#pragma config FPLLODIV = DIV_1         // System PLL Output Clock Divider (PLL Divide by 1)

// DEVCFG1
#pragma config FNOSC = PRIPLL           // Oscillator Selection Bits (Primary Osc w/PLL (XT+,HS+,EC+PLL))
#pragma config FSOSCEN = ON             // Secondary Oscillator Enable (Enabled)
#pragma config IESO = ON                // Internal/External Switch Over (Enabled)
#pragma config POSCMOD = HS             // Primary Oscillator Configuration (HS osc mode)
#pragma config OSCIOFNC = OFF           // CLKO Output Signal Active on the OSCO Pin (Disabled)
#pragma config FPBDIV = DIV_8           // Peripheral Clock Divisor (Pb_Clk is Sys_Clk/8)
#pragma config FCKSM = CSDCMD           // Clock Switching and Monitor Selection (Clock Switch Disable, FSCM Disabled)
#pragma config WDTPS = PS1048576        // Watchdog Timer Postscaler (1:1048576)
#pragma config FWDTEN = OFF             // Watchdog Timer Enable (WDT Disabled (SWDTEN Bit Controls))

// DEVCFG0
#pragma config DEBUG = OFF              // Background Debugger Enable (Debugger is disabled)
#pragma config ICESEL = ICS_PGx2        // ICE/ICD Comm Channel Select (ICE EMUC2/EMUD2 pins shared with PGC2/PGD2)
#pragma config PWP = OFF                // Program Flash Write Protect (Disable)
#pragma config BWP = OFF                // Boot Flash Write Protect bit (Protection Disabled)
#pragma config CP = OFF                 // Code Protect (Protection Disabled)

// #pragma config statements should precede project file includes.
// Use project enums instead of #define for ON and OFF.

#include <xc.h>
#include <stdio.h>
#include <stdint.h>
#include "lcd.h"            // Inclui header de funções
#include "eeprom_24lc.h"    // Driver da EEPROM

void delay_us(unsigned int us){ for(unsigned int i=0;i<us*12;i++) asm("nop"); }
void delay_ms(unsigned int ms){ for(unsigned int i=0;i<ms*8000;i++) asm("nop"); }

void main(void) {
    // 1. CONFIGURAÇÃO DE HARDWARE
    AD1PCFG = 0xFFFF;       // Tudo Digital
    DDPCONbits.JTAGEN = 0;  // Libera pinos do PORTB e PORTD
    
    // Configura RD0 e RD1 como saídas (LED 1 e 2 na EasyPIC)
    TRISDbits.TRISD0 = 0;   // LED 1 (Comunicação)
    TRISDbits.TRISD1 = 0;   // LED 2 (Status Permanente)

    // --- AÇÃO 1: ACENDER LED PERMANENTE ---
    LATDbits.LATD1 = 1;     // LED RD1 acende agora e não apaga mais
    LATDbits.LATD0 = 0;     // LED RD0 começa apagado

    delay_ms(1000);         // Pausa para observação

    // 2. INICIALIZAÇÃO I2C
    EEPROM_Init(100000); 

    // 3. TESTE DE COMUNICAÇÃO (Sync)
    // Se o código passar daqui, significa que os pull-ups I2C estão OK
    Sync_Logins_To_RAM();
    
    // --- AÇÃO 2: PISCADA DE SUCESSO (LED RD0) ---
    // Pisca 5 vezes rápido para avisar: "Consegui ler a EEPROM!"
    for(int i=0; i<5; i++) {
        LATDbits.LATD0 = 1; delay_ms(100);
        LATDbits.LATD0 = 0; delay_ms(100);
    }

    // 4. TESTE DE LÓGICA (Busca usuário 1111)
    int16_t index = Find_User_Index(1111);

    if (index == -1) {
        // Se NÃO encontrou: RD1 (Aceso) e RD0 (Piscando Lento)
        while(1) {
            LATDbits.LATD0 = !LATDbits.LATD0;
            delay_ms(500);
        }
    } else {
        // Se ENCONTROU: Ambos ACESOS PERMANENTES
        LATDbits.LATD0 = 1;
        LATDbits.LATD1 = 1;
        while(1);
    }
}