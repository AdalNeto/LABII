#ifndef _SERIAL_H
#define _SERIAL_H

void serial_init(void);
void enviar_byte(uint8_t byte);
unsigned char aguarda_ack(void);
uint8_t enviar_com_ack(uint8_t dado);
unsigned char digitalReadFiltered(volatile unsigned int *port,unsigned int pin);
unsigned char receber_byte(void);
void enviar_ack(void);
uint8_t receber_frame(uint8_t *dado);

#endif
