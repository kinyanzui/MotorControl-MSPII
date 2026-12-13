#ifndef I2C_H
#define I2C_H
#include <stdint.h>

#define I2C_SCL_HZ 100000UL
#define I2C_OK  1
#define I2C_ERR 0

void    I2C_init(void);
uint8_t I2C_start(uint8_t address_byte);   /* address already shifted, R/W bit included */
void    I2C_stop(void);
uint8_t I2C_write(uint8_t data);
#endif
