#include <xc.h>
#include "../header/timer.h"

// Suponha que seu Fcy = 16MHz (Fosc = 32MHz com PLL /2), ent?o 1 ciclo = 62,5ns
void timer1_init() {
    T1CONbits.ON = 0;     // Desliga o timer
    T1CONbits.TCS = 0;     // Clock interno (Fcy)
    T1CONbits.TGATE = 0;   // Disable Gated Timer mode
    T1CONbits.TCKPS = 0b01; // Prescaler 1:8

    TMR1 = 0x0000;         // Zera o timer
    PR1 = 0xFFFF;          // Valor m?ximo (ajustaremos nas fun??es de delay)

    IFS0bits.T1IF = 0;     // Limpa flag de interrup??o
    T1CONbits.ON = 1;     // Liga o timer
}

void delay_us(unsigned int us) { for(unsigned int i=0; i < us * 4; i++) asm("nop"); }

void delay_ms(unsigned int ms) { for(unsigned int i=0; i < ms * 4000; i++) asm("nop"); }

/*
void _delay_ms(unsigned int ms) {
    unsigned int i, j;
    for(i = 0; i < ms; i++) {
        for(j = 0; j < 1000; j++) {
            Nop();
        }
    }
}

void _delay_us(unsigned int ms) {
    unsigned int i, j;
    for(i = 0; i < ms; i++) {
        for(j = 0; j < 1; j++) {
            Nop();
        }
    }
}
*/
