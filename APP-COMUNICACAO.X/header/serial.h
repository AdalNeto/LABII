#ifndef _SERIAL_H
#define _SERIAL_H

#include <stdint.h>

// Funções base do driver
void serial_init(void);
void enviar_byte(uint8_t byte);
unsigned char aguarda_ack(void);
uint8_t enviar_com_ack(uint8_t dado);
unsigned char digitalReadFiltered(volatile unsigned int *port,unsigned int pin);
unsigned char receber_byte(void);
void enviar_ack(void);
uint8_t receber_frame(uint8_t *dado);

// --- Novas funções de integração para o Main ---

/**
 * Envia 4 bytes seguidos (usado para login e senha)
 */
void serial_send_4bytes(uint8_t *dados);

/**
 * Notifica a rede sobre a criação de um novo usuário
 */
void broadcast_add_user(uint8_t *login, uint8_t *pass, uint8_t master);

/**
 * Notifica a rede sobre a exclusão de um usuário
 */
void broadcast_del_user(uint8_t *login);

/**
 * Notifica a rede sobre a mudança de sala de um usuário
 */
void broadcast_move(uint8_t *login, uint8_t room);

#endif