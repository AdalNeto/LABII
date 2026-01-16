#include "eeprom_24lc.h"

uint16_t ramLoginTable[MAX_USERS];

void EEPROM_Init(uint32_t i2c_clock) {
    I2C1CON = 0;
    I2C1BRG = (PB_CLOCK / (2 * i2c_clock)) - 2;
    I2C1CONbits.ON = 1;
}

void I2C_Start(void) {
    I2C1CONbits.SEN = 1;
    while (I2C1CONbits.SEN);
}

void I2C_Restart(void) {
    I2C1CONbits.RSEN = 1;
    while (I2C1CONbits.RSEN);
}

void I2C_Stop(void) {
    I2C1CONbits.PEN = 1;
    while (I2C1CONbits.PEN);
}

void I2C_WriteByte(uint8_t data) {
    I2C1TRN = data;
    while (I2C1STATbits.TRSTAT);
}

uint8_t I2C_ReadByte(int ack) {
    I2C1CONbits.RCEN = 1;
    while (!I2C1STATbits.RBF);
    I2C1CONbits.ACKDT = !ack; 
    I2C1CONbits.ACKEN = 1;
    while (I2C1CONbits.ACKEN);
    return I2C1RCV;
}

void Save_User(uint16_t index, UserRecord user) {
    if (index >= MAX_USERS) return;
    uint16_t mem_addr = index * sizeof(UserRecord);
    uint8_t *ptr = (uint8_t*)&user;

    uint8_t controlByte = 0xA0 | ((uint8_t)((mem_addr >> 8) & 0x03) << 1);

    I2C_Start();
    I2C_WriteByte(controlByte);
    I2C_WriteByte((uint8_t)(mem_addr & 0xFF));

    for (int i = 0; i < sizeof(UserRecord); i++) {
        I2C_WriteByte(ptr[i]);
    }
    I2C_Stop();
    
    ramLoginTable[index] = user.login;
    for(volatile int wait=0; wait<30000; wait++);
}

UserRecord Get_User(uint16_t index) {
    UserRecord user = {0xFFFF, 0xFFFF, 0, 0};
    if (index >= MAX_USERS) return user;
    
    uint16_t mem_addr = index * sizeof(UserRecord);
    uint8_t *ptr = (uint8_t*)&user;
    uint8_t controlByte = 0xA0 | ((uint8_t)((mem_addr >> 8) & 0x03) << 1);

    I2C_Start();
    I2C_WriteByte(controlByte);
    I2C_WriteByte((uint8_t)(mem_addr & 0xFF));
    
    I2C_Restart();
    I2C_WriteByte(controlByte | 0x01);

    for (int i = 0; i < sizeof(UserRecord); i++) {
        ptr[i] = I2C_ReadByte(i < (sizeof(UserRecord) - 1));
    }
    I2C_Stop();
    return user;
}

void Sync_Logins_To_RAM(void) {
    for (int i = 0; i < MAX_USERS; i++) {
        UserRecord temp = Get_User(i);
        ramLoginTable[i] = temp.login;
    }
}

int16_t Find_User_Index(uint16_t typedLogin) {
    for (int16_t i = 0; i < MAX_USERS; i++) {
        if (ramLoginTable[i] == typedLogin && ramLoginTable[i] != 0xFFFF) {
            return i;
        }
    }
    return -1;
}

int16_t Get_Free_Index(void) {
    for (int16_t i = 0; i < MAX_USERS; i++) {
        if (ramLoginTable[i] == 0xFFFF) return i;
    }
    return -1;
}