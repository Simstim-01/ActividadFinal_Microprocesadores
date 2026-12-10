#ifndef I2C_H_
#define I2C_H_
#include <stdbool.h>
#include <stdint.h>

void i2c_init(void);
/* Regresan false si hay NACK o se agota el tiempo de espera */
bool i2c_write_reg(uint8_t addr, uint8_t reg, uint8_t value);
bool i2c_read_regs(uint8_t addr, uint8_t reg, uint8_t *buf, uint8_t len);

#endif
