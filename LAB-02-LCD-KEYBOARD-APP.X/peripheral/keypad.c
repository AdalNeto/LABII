#include <xc.h>
#include <sys/attribs.h>
#include <stdbool.h> 
#include <string.h>
#include "../header/keypad.h"
#include "../header/timer.h"

// Variável Global para Debug
volatile char GLOBAL_TECLA_TESTE = 0;

extern volatile unsigned int input_current_size;
extern volatile int input_password_int;
extern volatile char asterisk[5];
volatile unsigned int oldG, newG; 

volatile char last_key = 0;
volatile bool key_ready = false;

void keyboard_init(void){
    INTCONSET = _INTCON_MVEC_MASK;
    __builtin_enable_interrupts();
    Keyboard_Configs();
}

void Keyboard_Configs(void){
    // Configura RA0-RA4 como SAÍDA (Linhas)
    TRISACLR = 0x1F;
    
    // Configura RG6-RG9 como ENTRADA (Colunas)
    TRISGSET = 0x3C0; 
    
    LATACLR = 0x1F; 
    
    CNCONSET = _CNCON_ON_MASK; 
    oldG = PORTG;
    
    // Habilita CN nos pinos RG6-RG9 (CN8, CN9, CN10, CN11 geralmente)
    // Nota: Verifique se 0xF00 é a máscara correta para os pinos CN de RG6-RG9 no datasheet do 795F
    CNENSET = 0xF00; 
    CNPUESET = 0xF00; 
    
    IPC6bits.CNIP = 3; 
    IPC6bits.CNIS = 0;
    IFS1CLR = _IFS1_CNIF_MASK; 
    IEC1SET = _IEC1_CNIE_MASK; 
}

void __ISR(_CHANGE_NOTICE_VECTOR, IPL3SOFT) KeyBoardInterrupt(void)
{
    IEC1CLR = _IEC1_CNIE_MASK;

    unsigned int port_g_read = PORTG; 
    unsigned int col_bits = (~port_g_read & 0x3C0) >> 6;

    if (col_bits && !key_ready)
    {
        unsigned int col = 0;
        unsigned int temp_c = col_bits;
        while (temp_c >>= 1) col++;

        int row_detectada = -1;

        for(int r = 0; r < 5; r++) {
            LATASET = 0x1F; 
            LATACLR = (1 << r); 

            for(int i=0; i<200; i++) asm("nop");

            if ( !((PORTG >> (col + 6)) & 1) ) {
                row_detectada = r;
                break;
            }
        }

        if (row_detectada != -1) {
            last_key = Key(row_detectada, col);
            key_ready = true;
        }
    }

    LATACLR = 0x1F; 
    unsigned int dummy = PORTG; 

    IFS1CLR = _IFS1_CNIF_MASK;
    IEC1SET = _IEC1_CNIE_MASK;
}

/*void __ISR(_CHANGE_NOTICE_VECTOR, IPL3SOFT) KeyBoardInterrupt(void)
{
    IEC1CLR = _IEC1_CNIE_MASK;

    unsigned int newG = PORTG;
    unsigned int temp = (~newG & 0x000003C0) >> 6;

    if (temp && !key_ready)
    {
        unsigned int col = 0;
        while (temp >>= 1) col++;

        last_key = Key(0, col); // <<< linha fixa por enquanto
        key_ready = true;
    }

    IFS1CLR = _IFS1_CNIF_MASK;
    IEC1SET = _IEC1_CNIE_MASK;
}*/

const char Key(unsigned int row, unsigned int column){
    const char KeyMatrix[5][4] = {
        {'<','0','>','S'},
        {'7','8','9','X'},
        {'4','5','6','v'},
        {'1','2','3','^'},
        {'A','B','#','*'}
    };
    // Proteção simples para não acessar memória fora da matriz
    if(row > 4 || column > 3) return '?';
    
    return KeyMatrix[row][column];
}