#include <xc.h>
#include <stdint.h>
#include <stdbool.h>
#include "header/lcd.h"
#include "header/timer.h"
#include "header/keypad.h"
#include "header/serial.h"

#define MAX_USERS 50
#define VAZIO 11 
#define THIS_ROOM 1 // ID desta sala espec�fica

typedef enum {
    STATE_SPLASH, STATE_LOGIN_HOME, STATE_AUTH_ADMIN,   
    STATE_ADD_USER, STATE_DEL_USER, STATE_SUCCESS, STATE_FAILURE
} SystemState;

typedef struct {
    uint8_t login[4];     
    uint8_t password[4];  
    uint8_t is_master; 
    uint8_t is_inside;    
    uint8_t room;         // 0 se fora, ID da sala se dentro
    bool is_active;       
} User;

User database[MAX_USERS];
SystemState current_state = STATE_SPLASH; 
SystemState pending_admin_state = STATE_LOGIN_HOME; 

extern volatile char last_key;
extern volatile bool key_ready;

uint8_t temp_login[4] = {VAZIO, VAZIO, VAZIO, VAZIO};
uint8_t temp_pass[4]  = {VAZIO, VAZIO, VAZIO, VAZIO};
uint8_t is_new_master = 0; 
uint8_t digito_pos = 0;
uint8_t linha_foco = 1; 
bool update_screen = true; 

void reset_temp_data() {
    for(int i=0; i<4; i++) { temp_login[i] = VAZIO; temp_pass[i] = VAZIO; }
    digito_pos = 0; linha_foco = 1; is_new_master = 0; update_screen = true; 
}

uint8_t comparar(uint8_t *a, uint8_t *b) {
    for(uint8_t i = 0; i < 4; i++) if(a[i] != b[i]) return 0;
    return 1;
}

// Escuta atualiza��es de outros dispositivos (E2=Clock, E3=Data)
void verificar_sincronizacao_serial() {
    // RE2 � o seu CLOCK_RX (conforme definido no seu serial.c)
    if (PORTEbits.RE2 == 0) { 
        LATFbits.LATF0 = 1; // LIGA LED RF0: Iniciando recep��o
        
        uint8_t opcode;
        if (receber_frame(&opcode)) {
            uint8_t r_log[4], r_pass[4], r_extra;
            
            if (opcode == 0x01) { // NOVO USU�RIO REMOTO
                for(int i=0; i<4; i++) receber_frame(&r_log[i]);
                for(int i=0; i<4; i++) receber_frame(&r_pass[i]);
                receber_frame(&r_extra);
                
                for(int i=0; i<MAX_USERS; i++) {
                    if(!database[i].is_active) {
                        for(int j=0; j<4; j++) {
                            database[i].login[j] = r_log[j];
                            database[i].password[j] = r_pass[j];
                        }
                        database[i].is_master = r_extra;
                        database[i].is_active = true;
                        database[i].room = 0;
                        break;
                    }
                }
            } 
            else if (opcode == 0x02) { // REMO��O REMOTA
                for(int i=0; i<4; i++) receber_frame(&r_log[i]);
                for(int i=0; i<MAX_USERS; i++) {
                    if(database[i].is_active && comparar(r_log, database[i].login)) {
                        database[i].is_active = false;
                        break;
                    }
                }
            }
            else if (opcode == 0x03) { // MOVIMENTA��O REMOTA
                for(int i=0; i<4; i++) receber_frame(&r_log[i]);
                receber_frame(&r_extra);
                for(int i=0; i<MAX_USERS; i++) {
                    if(database[i].is_active && comparar(r_log, database[i].login)) {
                        database[i].room = r_extra;
                        database[i].is_inside = (r_extra > 0);
                        break;
                    }
                }
            }
        }
        
        // Pequeno atraso para o olho humano perceber a piscada em frames curtos
        delay_ms(2); 
        LATFbits.LATF0 = 0; // DESLIGA LED RF0: Fim do processo
    }
}

void atualizar_campo(uint8_t *vet, uint8_t pos, uint8_t linha, bool ativo, bool mascara) {
    lcd_goto(linha, 3); 
    for(uint8_t i = 0; i < 4; i++) {
        if(ativo && i == pos) lcd_data('|'); else lcd_data(' ');
        if(vet[i] == VAZIO) lcd_data(' ');
        else mascara ? lcd_data('*') : lcd_data(vet[i] + '0');
    }
}

int main(void) {
    AD1PCFG = 0xFFFF; DDPCONbits.JTAGEN = 0;
    TRISEbits.TRISE0 = 0; LATEbits.LATE0 = 0;TRISFbits.TRISF1 = 0; // Define RF1 como sa�da
    LATFbits.LATF1 = 0;   // Garante que a porta comece fechada
    lcd_init(); keyboard_init(); serial_init();
    
    TRISFbits.TRISF0 = 0; // Configura RF0 como sa�da (LED de Status Serial)
    LATFbits.LATF0 = 0;   // Inicia com o LED apagado
    
    for(int i=0; i<MAX_USERS; i++) database[i].is_active = false;
    for(int i=0; i<4; i++) { database[0].login[i]=0; database[0].password[i]=0; }
    database[0].is_master = 1; database[0].is_active = true; database[0].room = 0;

    lcd_clear();
    lcd_puts("      LAB", 1, 0);
    lcd_puts(" ENGG53 - LABII", 2, 0);
    for(int i = 0; i < 30; i++) { if(key_ready) { key_ready = false; break; } delay_ms(1); }
    
    current_state = STATE_LOGIN_HOME;

    while(1) {
        verificar_sincronizacao_serial();

        if(update_screen) {
            lcd_clear();
            switch(current_state) {
                case STATE_LOGIN_HOME:
                    lcd_puts("--- ENTRADA ---", 0, 0); lcd_puts("LOGIN:", 1, 0); lcd_puts("SENHA:", 2, 0); break;
                case STATE_AUTH_ADMIN:
                    lcd_puts("ACESSO MESTRE", 0, 1); lcd_puts("LOGIN:", 1, 0); lcd_puts("SENHA:", 2, 0); break;
                case STATE_ADD_USER:
                    lcd_puts("NOVO REGISTRO", 0, 1); lcd_puts("LOGIN:", 1, 0); lcd_puts("SENHA:", 2, 0); lcd_puts("TIPO:", 3, 0); break;
                case STATE_DEL_USER:
                    lcd_puts("DELETAR USUARIO", 0, 0); lcd_puts("LOGIN:", 1, 0); break;
                case STATE_SUCCESS: lcd_puts("--- SUCESSO ---", 0, 0); break;
                case STATE_FAILURE: lcd_puts("--- FALHA ---", 0, 2); break;
            }
            update_screen = false;
        }

        if(current_state <= STATE_DEL_USER && current_state != STATE_SPLASH) {
            atualizar_campo(temp_login, digito_pos, 1, (linha_foco == 1), false);
            if(current_state != STATE_DEL_USER) atualizar_campo(temp_pass, digito_pos, 2, (linha_foco == 2), (current_state != STATE_ADD_USER));
            if(current_state == STATE_ADD_USER) {
                lcd_goto(3, 3); is_new_master ? lcd_puts("MASTER", 3, 3) : lcd_puts("COMUM ", 3, 3);
            }
        }

        if(key_ready) {
            char key = last_key; key_ready = false;
            if(key == 'A' || key == 'B') {
                if(current_state != STATE_LOGIN_HOME) current_state = STATE_LOGIN_HOME;
                else { pending_admin_state = (key == 'A') ? STATE_ADD_USER : STATE_DEL_USER; current_state = STATE_AUTH_ADMIN; }
                reset_temp_data(); continue;
            }
            if(key == '<') { 
                if(digito_pos > 0) digito_pos--; else if(linha_foco == 2) { linha_foco = 1; digito_pos = 3; }
                linha_foco == 1 ? (temp_login[digito_pos] = VAZIO) : (temp_pass[digito_pos] = VAZIO); continue;
            }
            if(key >= '0' && key <= '9') {
                if(linha_foco == 1) { temp_login[digito_pos] = key - '0'; if(digito_pos < 3) digito_pos++; else { linha_foco = 2; digito_pos = 0; } }
                else { temp_pass[digito_pos] = key - '0'; if(digito_pos < 3) digito_pos++; } continue;
            }
            if(key == '#' && current_state == STATE_ADD_USER) { is_new_master = !is_new_master; continue; }

            if(key == 'S') {
                uint8_t log_f[4], pass_f[4];
                for(int i=0; i<4; i++) { log_f[i] = (temp_login[i] == VAZIO) ? 0 : temp_login[i]; pass_f[i] = (temp_pass[i] == VAZIO) ? 0 : temp_pass[i]; }

                if(current_state == STATE_LOGIN_HOME) {
                    int idx = -1;
                    for(int i=0; i<MAX_USERS; i++) if(database[i].is_active && comparar(log_f, database[i].login) && comparar(pass_f, database[i].password)) { idx = i; break; }
                    
                    if(idx != -1) {
                        // L�GICA DE SALAS
                        if(database[idx].room != 0 && database[idx].room != THIS_ROOM && !database[idx].is_master) {
                            // Est� em outra sala e n�o � mestre
                            lcd_clear(); lcd_puts("EM OUTRA SALA", 1, 1);
                            delay_ms(30); current_state = STATE_LOGIN_HOME;
                        } else {
                            // Pode entrar/sair
                            database[idx].is_inside = !database[idx].is_inside;
                            database[idx].room = database[idx].is_inside ? THIS_ROOM : 0;
                            broadcast_move(database[idx].login, database[idx].room);

                            LATFbits.LATF1 = 1; lcd_clear();
                            lcd_puts(database[idx].is_inside ? "BEM-VINDO" : "ATE LOGO", 1, 3);
                            for(int t = 0; t < 30; t++) { if(key_ready && last_key == 'S') { key_ready = false; break; } delay_ms(2); }
                            LATFbits.LATF1 = 0;
                        }
                    } else {
                        lcd_clear(); lcd_puts("DADOS ERRADOS", 1, 1);
                        delay_ms(30);
                    }
                }
                else if(current_state == STATE_AUTH_ADMIN) {
                    bool ok = false;
                    for(int i=0; i<MAX_USERS; i++) if(database[i].is_active && database[i].is_master && comparar(log_f, database[i].login) && comparar(pass_f, database[i].password)) { ok = true; break; }
                    if(ok) { current_state = pending_admin_state; reset_temp_data(); continue; }
                    else { lcd_clear(); lcd_puts("NAO E MESTRE", 1, 1); delay_ms(30); }
                }
                else if(current_state == STATE_ADD_USER) {
                    int slot = -1;
                    for(int i=0; i<MAX_USERS; i++) if(!database[i].is_active) { slot = i; break; }
                    if(slot != -1) {
                        for(int i=0; i<4; i++) { database[slot].login[i]=log_f[i]; database[slot].password[i]=pass_f[i]; }
                        database[slot].is_master = is_new_master; database[slot].is_active = true; database[slot].room = 0;
                        broadcast_add_user(log_f, pass_f, is_new_master);
                        lcd_clear(); lcd_puts("USUARIO SALVO", 1, 1); delay_ms(30);
                    }
                }
                else if(current_state == STATE_DEL_USER) {
                    bool del = false;
                    for(int i=1; i<MAX_USERS; i++) if(database[i].is_active && comparar(log_f, database[i].login)) { 
                        database[i].is_active = false; broadcast_del_user(log_f); del = true; break; 
                    }
                    lcd_clear(); lcd_puts(del ? "REMOVIDO" : "NAO ENCONTRADO", 1, 1); delay_ms(30);
                }
                current_state = STATE_LOGIN_HOME; reset_temp_data();
            }
        }
    }
    return 0;
}