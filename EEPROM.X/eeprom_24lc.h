#ifndef EEPROM_24LC_H
#define EEPROM_24LC_H

#include <xc.h>
#include <stdint.h>

// Configurações de Hardware
#define PB_CLOCK        10000000L  // Frequência Periférica (ajuste se necessário)
#define I2C_CLOCK_FREQ  100000     // 100kHz padrão para I2C
#define MAX_USERS       50        // Limite para 1024 bytes (aprox. 10 bytes por user)

// Estrutura do Usuário (8 bytes total)
typedef struct {
    uint16_t login;     // 2 bytes
    uint16_t password;  // 2 bytes
    uint8_t  is_master; // 1 byte
    uint8_t  is_inside; // 1 byte
    uint16_t reserved;  // 2 bytes (preenchimento para alinhar)
} UserRecord;

// Protótipos das Funções
void EEPROM_Init(uint32_t i2c_clock);
void Save_User(uint16_t index, UserRecord user);
UserRecord Get_User(uint16_t index);
void Sync_Logins_To_RAM(void);
int16_t Find_User_Index(uint16_t typedLogin);
int16_t Get_Free_Index(void);

#endif