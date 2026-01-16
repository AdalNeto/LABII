#ifndef KEYBOARD_H
#define KEYBOARD_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h> 

extern volatile char GLOBAL_TECLA_TESTE; 
extern volatile bool key_ready;
extern volatile char last_key;

void Keyboard_Configs(void);
void keyboard_init(void);
const char Key(unsigned int row, unsigned int column);
char keypad_scan(int col);

/*// Funções auxiliares
int Char_to_int(const char* input_char);
void Int_to_char(int input_integer, char* result_char);
bool Search_password(int input_password);*/

#ifdef __cplusplus
}
#endif

#endif