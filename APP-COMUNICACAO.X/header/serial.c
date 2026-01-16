#include <xc.h>
#include <stdint.h>
#include <sys/attribs.h>
#include "../header/serial.h"
#include "../header/serial_config.h"
#include "../header/timer.h"

void serial_init(){
    // Configuração de pinos fixos
    CLOCK_TX_TRIS = 0; DATA_TX_TRIS = 0; // saída
    CLOCK_RX_TRIS = 1; DATA_RX_TRIS = 1; // entrada
}

void enviar_byte(uint8_t byte){
    CLOCK_TX_OUT = 1; delay_ms(1);
    CLOCK_TX_OUT = 0; delay_ms(1);
    for(int i=0;i<8;i++){
        DATA_TX_OUT = (byte>>i)&1;
        delay_us(10);
        CLOCK_TX_OUT = 1; delay_us(50);
        CLOCK_TX_OUT = 0; delay_us(50);
    }
    DATA_TX_OUT = 0;
    CLOCK_TX_OUT = 0;
}

unsigned char aguarda_ack(void){
    unsigned int timeout=0;
    while(DATA_RX_IN==0){
        delay_us(10);
        if(++timeout>500) return 0;
    }
    while(DATA_RX_IN==1);
    return 1;
}

uint8_t enviar_com_ack(uint8_t dado){
    for(int i=0;i<MAX_RETRY;i++){
        enviar_byte(PREAMBLE);
        enviar_byte(dado);
        enviar_byte(dado^0xFF);
        if(aguarda_ack()) return 1;
        delay_ms(10);
    }
    return 0;
}

// RX
unsigned char digitalReadFiltered(volatile unsigned int *port,unsigned int pin){
    unsigned char cnt=0;
    for(int i=0;i<5;i++){ if((*port>>pin)&1) cnt++; delay_us(2); }
    return (cnt>=3);
}

unsigned char receber_byte(void){
    unsigned char byte=0;
    unsigned int timeout=0;

    while(!digitalReadFiltered(&PORTE,2)){ if(++timeout>500) return 0xFF; delay_us(20);}
    while(digitalReadFiltered(&PORTE,2)){ if(++timeout>500) return 0xFF; delay_us(20);}

    for(int i=0;i<8;i++){
        timeout=0;
        while(!digitalReadFiltered(&PORTE,2)){ if(++timeout>500) return 0xFF; delay_us(20);}
        delay_us(25);
        if(digitalReadFiltered(&PORTE,3)) byte|=(1<<i);
        timeout=0;
        while(digitalReadFiltered(&PORTE,2)){ if(++timeout>500) return 0xFF; delay_us(20);}
    }
    return byte;
}

void enviar_ack(void){
    // fixo: DATA_RX_TRIS sempre entrada, então temporariamente força LAT
    TRISEbits.TRISE3=0; // saída
    LATEbits.LATE3 = 1; delay_us(500); LATEbits.LATE3=0;
    TRISEbits.TRISE3=1; // volta entrada
}

uint8_t receber_frame(uint8_t *dado){
    uint8_t pre=receber_byte();
    if(pre!=PREAMBLE) return 0;
    uint8_t d=receber_byte();
    uint8_t chk=receber_byte();
    if((d^0xFF)!=chk) return 0;
    *dado=d;
    enviar_ack();
    return 1;
}

// Envia 4 bytes seguidos (para Login ou Senha)
void serial_send_4bytes(uint8_t *dados) {
    for(int i = 0; i < 4; i++) {
        enviar_com_ack(dados[i]);
    }
}

// Opcode 0x01: Novo Usuário (Login + Senha + Master)
void broadcast_add_user(uint8_t *login, uint8_t *pass, uint8_t master) {
    enviar_com_ack(0x01); 
    serial_send_4bytes(login);
    serial_send_4bytes(pass);
    enviar_com_ack(master);
}

// Opcode 0x02: Deletar Usuário
void broadcast_del_user(uint8_t *login) {
    enviar_com_ack(0x02);
    serial_send_4bytes(login);
}

// Opcode 0x03: Movimentação de Sala
void broadcast_move(uint8_t *login, uint8_t room) {
    enviar_com_ack(0x03);
    serial_send_4bytes(login);
    enviar_com_ack(room);
}