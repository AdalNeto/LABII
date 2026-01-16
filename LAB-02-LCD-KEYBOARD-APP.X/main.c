#include <xc.h>
#include <stdint.h>
#include <stdbool.h>
#include "header/lcd.h"
#include "header/timer.h"
#include "header/keypad.h"
#include "header/serial.h"

#define MAX_USERS 50
#define VAZIO 11 


typedef enum {
    STATE_SPLASH,       
    STATE_LOGIN_HOME,   
    STATE_AUTH_ADMIN,   
    STATE_ADD_USER,     
    STATE_DEL_USER,
    STATE_SUCCESS,
    STATE_FAILURE
} SystemState;

typedef struct {
    uint8_t login[4];     
    uint8_t password[4];  
    uint8_t is_master; 
    uint8_t is_inside;    
    bool is_active;       
} User;

// ================= VARIAVEIS GLOBAIS =================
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

// ================= FUNCOES AUXILIARES =================

void reset_temp_data() {
    for(int i=0; i<4; i++) { temp_login[i] = VAZIO; temp_pass[i] = VAZIO; }
    digito_pos = 0; 
    linha_foco = 1; 
    is_new_master = 0;
    update_screen = true; 
}

uint8_t comparar(uint8_t *a, uint8_t *b) {
    for(uint8_t i = 0; i < 4; i++) if(a[i] != b[i]) return 0;
    return 1;
}

void atualizar_campo(uint8_t *vet, uint8_t pos, uint8_t linha, bool ativo, bool mascara) {
    lcd_goto(linha, 3); 
    for(uint8_t i = 0; i < 4; i++) {
        if(ativo && i == pos) lcd_data('|');
        else lcd_data(' ');
        
        if(vet[i] == VAZIO) lcd_data(' ');
        else {
            if(mascara) lcd_data('*');
            else lcd_data(vet[i] + '0');
        }
    }
}

// ================= LOOP PRINCIPAL =================

int main(void) {
        
    AD1PCFG = 0xFFFF;
    DDPCONbits.JTAGEN = 0;
    
    TRISEbits.TRISE0 = 0; // Define RE0 como sa�da
    LATEbits.LATE0 = 0;

    lcd_init();
    keyboard_init();
    //---SERIAL
    serial_init();
    //---SERIAL
    
    for(int i=0; i<MAX_USERS; i++) database[i].is_active = false;
    for(int i=0; i<4; i++) { database[0].login[i]=0; database[0].password[i]=0; }
    database[0].is_master = 1; database[0].is_active = true;

    lcd_clear();
    lcd_puts("      LAB", 1, 0);
    lcd_puts(" ENGG53 - LABII", 2, 0);
    
    for(int i = 0; i < 30; i++) { 
        if(key_ready) { key_ready = false; break; }
        delay_ms(1);
    }
    
    current_state = STATE_LOGIN_HOME;
    update_screen = true;

    while(1) {
        
        if(update_screen) {
            lcd_clear();
            switch(current_state) {
                case STATE_LOGIN_HOME:
                    lcd_puts("--- ENTRADA ---", 0, 0);
                    lcd_puts("LOGIN:", 1, 0); 
                    lcd_puts("SENHA:", 2, 0);
                    break;
                case STATE_AUTH_ADMIN:
                    lcd_puts("ACESSO MESTRE", 0, 1);
                    lcd_puts("LOGIN:", 1, 0); 
                    lcd_puts("SENHA:", 2, 0);
                    break;
                case STATE_ADD_USER:
                    lcd_puts("NOVO REGISTRO", 0, 1);
                    lcd_puts("LOGIN:", 1, 0); 
                    lcd_puts("SENHA:", 2, 0);
                    lcd_puts("TIPO:", 3, 0); 
                    break;
                case STATE_DEL_USER:
                    lcd_puts("DELETAR USUARIO", 0, 0);
                    lcd_puts("LOGIN:", 1, 0);
                    break;
                case STATE_SUCCESS:
                    lcd_puts("--- SUCESSO ---", 0, 0);
                    break;
                case STATE_FAILURE:
                    lcd_puts("--- FALHA ---", 0, 2);
                    break;
            }
            update_screen = false;
        }

        
        if(current_state <= STATE_DEL_USER && current_state != STATE_SPLASH) {
            atualizar_campo(temp_login, digito_pos, 1, (linha_foco == 1), false);
            
            if(current_state != STATE_DEL_USER) {
                atualizar_campo(temp_pass, digito_pos, 2, (linha_foco == 2), (current_state == STATE_ADD_USER ? false : true));
            }
            
            
            if(current_state == STATE_ADD_USER) {
                lcd_goto(3, 3); 
                if(is_new_master) {
                    lcd_puts("MASTER", 3, 3);
                } else {
                    lcd_puts("COMUM ", 3, 3); 
                }
            }
        }

        if(key_ready) {
            char key = last_key;
            key_ready = false;

            if(key == 'A' || key == 'B') {
                if(current_state != STATE_LOGIN_HOME) current_state = STATE_LOGIN_HOME;
                else {
                    pending_admin_state = (key == 'A') ? STATE_ADD_USER : STATE_DEL_USER;
                    current_state = STATE_AUTH_ADMIN;
                }
                reset_temp_data();
                continue;
            }

            if(key == '<') { 
                if(digito_pos > 0) digito_pos--;
                else if(linha_foco == 2) { linha_foco = 1; digito_pos = 3; }
                if(linha_foco == 1) temp_login[digito_pos] = VAZIO;
                else temp_pass[digito_pos] = VAZIO;
                continue;
            }

            if(key == '^') { linha_foco = 1; digito_pos = 0; continue; }
            if(key == 'v') { linha_foco = 2; digito_pos = 0; continue; }
            
            if(key >= '0' && key <= '9') {
                if(linha_foco == 1) {
                    temp_login[digito_pos] = key - '0';
                    if(digito_pos < 3) digito_pos++;
                    else { linha_foco = 2; digito_pos = 0; }
                } else {
                    temp_pass[digito_pos] = key - '0';
                    if(digito_pos < 3) digito_pos++;
                }
                continue;
            }

            if(key == '#' && current_state == STATE_ADD_USER) { 
                is_new_master = !is_new_master; 
                continue; 
            }

            if(key == 'S') {
                if (temp_login[0] == VAZIO || (current_state != STATE_DEL_USER && temp_pass[0] == VAZIO)) {
                    current_state = STATE_FAILURE; 
                    update_screen = true; 
                    lcd_clear(); 
                    lcd_puts("CAMPOS VAZIOS", 1, 1);
                    delay_ms(30);
                    current_state = STATE_LOGIN_HOME;
                    reset_temp_data();
                    continue; 
                }

                uint8_t log_final[4], pass_final[4];
                for(int i=0; i<4; i++) {
                    log_final[i] = (temp_login[i] == VAZIO) ? 0 : temp_login[i];
                    pass_final[i] = (temp_pass[i] == VAZIO) ? 0 : temp_pass[i];
                }

                if(current_state == STATE_LOGIN_HOME) {
                 
                    int idx = -1;
                    for(int i=0; i<MAX_USERS; i++) {
                        if(database[i].is_active && comparar(log_final, database[i].login) && comparar(pass_final, database[i].password))
                        { idx = i; break; }
                    }
                    if(idx != -1) {
                        database[idx].is_inside = !database[idx].is_inside;
                        
                        LATEbits.LATE0 = 1; // Liga a sa�da E0
                        
                        current_state = STATE_SUCCESS; 
                        update_screen = true;
                        lcd_clear();
                        lcd_puts(database[idx].is_inside ? "BEM-VINDO" : "ATE LOGO", 1, 3);
                        
                        for(int t = 0; t < 30; t++) { 
                            if(key_ready) {
                                if(last_key == 'S') { 
                                    key_ready = false; 
                                    break; 
                                }
                                key_ready = false; // Ignora outras teclas
                            }
                            delay_ms(2);
                        }
                        
                        LATEbits.LATE0 = 0; // Desliga a sa�da E0
                        
                    } else {
                        current_state = STATE_FAILURE; update_screen = true;
                        lcd_clear();
                        lcd_puts("DADOS ERRADOS", 1, 1);
                    }
                }
                else if(current_state == STATE_AUTH_ADMIN) {
      
                    bool ok = false;
                    for(int i=0; i<MAX_USERS; i++) {
                        if(database[i].is_active && database[i].is_master && comparar(log_final, database[i].login) && comparar(pass_final, database[i].password))
                        { ok = true; break; }
                    }
                    if(ok) { current_state = pending_admin_state; reset_temp_data(); continue; }
                    else { current_state = STATE_FAILURE; update_screen = true; lcd_clear(); lcd_puts("NAO E MESTRE", 1, 1); }
                }
                else if(current_state == STATE_ADD_USER) {
                    bool duplicado = false;
                    for(int i=0; i<MAX_USERS; i++) {
                        if(database[i].is_active && comparar(log_final, database[i].login)) {
                            duplicado = true;
                            break;
                        }
                    }

                    if(duplicado) {
                        current_state = STATE_FAILURE; 
                        update_screen = true; 
                        lcd_clear(); 
                        lcd_puts("LOGIN JA EXISTE", 1, 0);
                    } else {
                        int slot = -1;
                        for(int i=0; i<MAX_USERS; i++) if(!database[i].is_active) { slot = i; break; }
                        if(slot != -1) {
                            for(int i=0; i<4; i++) { database[slot].login[i]=log_final[i]; database[slot].password[i]=pass_final[i]; }
                            database[slot].is_master = is_new_master; database[slot].is_active = true;
                            current_state = STATE_SUCCESS; update_screen = true; lcd_clear(); lcd_puts("USUARIO SALVO", 1, 1);
                        }
                    }
                }
                else if(current_state == STATE_DEL_USER) {
                    bool del = false;
                    for(int i=1; i<MAX_USERS; i++) {
                        if(database[i].is_active && comparar(log_final, database[i].login)) { database[i].is_active = false; del = true; break; }
                    }
                    if(del) { current_state = STATE_SUCCESS; update_screen = true; lcd_clear(); lcd_puts("REMOVIDO", 1, 4); }
                    else { current_state = STATE_FAILURE; update_screen = true; lcd_clear(); lcd_puts("NAO ENCONTRADO", 1, 1); }
                }

                delay_ms(30);
                current_state = STATE_LOGIN_HOME;
                reset_temp_data();
            }
        }
    }
    return 0;
}