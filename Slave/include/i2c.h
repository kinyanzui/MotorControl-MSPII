#ifndef I2C_H
#define I2C_H
#include <stdint.h>

void    I2C_init(uint8_t address7);
/* Returns 1 and fills cmd/value when a new speed/position command arrived. */
uint8_t I2C_get(uint8_t *cmd, int16_t *value);

/* Set (from the TWI interrupt) the moment an emergency frame arrives.
 * Never cleared in software: only an MCU2 reset undoes it. */
extern volatile uint8_t g_estop;
#endif
