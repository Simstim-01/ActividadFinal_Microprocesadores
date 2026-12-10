#include <avr/io.h>
#include <util/twi.h>
#include "i2c.h"

void i2c_init(void)
{
    TWSR = 0;           /* prescaler = 1 */
    TWBR = 72;          /* SCL = 16 MHz / (16 + 2*72) = 100 kHz */
    TWCR = (1 << TWEN);
}

/* Lanza una operacion TWI, espera TWINT y regresa el estado (0 = timeout) */
static uint8_t twi_run(uint8_t control)
{
    uint16_t timeout = 20000;
    TWCR = control | (1 << TWINT) | (1 << TWEN);
    while (!(TWCR & (1 << TWINT))) {
        if (--timeout == 0) {
            TWCR = 0;           /* reinicia el modulo TWI */
            TWCR = (1 << TWEN);
            return 0;
        }
    }
    return TW_STATUS;
}

static void i2c_stop(void)
{
    uint16_t timeout = 20000;
    TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWSTO);
    while ((TWCR & (1 << TWSTO)) && --timeout) { }
}

static bool i2c_send(uint8_t byte, uint8_t expected)
{
    TWDR = byte;
    return twi_run(0) == expected;
}

/* START + SLA+W + direccion del registro */
static bool i2c_select(uint8_t addr, uint8_t reg)
{
    uint8_t st = twi_run(1 << TWSTA);
    if (st != TW_START && st != TW_REP_START) return false;
    return i2c_send((uint8_t)(addr << 1) | TW_WRITE, TW_MT_SLA_ACK)
        && i2c_send(reg, TW_MT_DATA_ACK);
}

bool i2c_write_reg(uint8_t addr, uint8_t reg, uint8_t value)
{
    bool ok = i2c_select(addr, reg) && i2c_send(value, TW_MT_DATA_ACK);
    i2c_stop();
    return ok;
}

bool i2c_read_regs(uint8_t addr, uint8_t reg, uint8_t *buf, uint8_t len)
{
    bool ok = i2c_select(addr, reg)
           && twi_run(1 << TWSTA) == TW_REP_START
           && i2c_send((uint8_t)(addr << 1) | TW_READ, TW_MR_SLA_ACK);

    for (uint8_t i = 0; ok && i < len; i++) {
        bool last = (i == len - 1);     /* NACK en el ultimo byte */
        uint8_t st = twi_run(last ? 0 : (1 << TWEA));
        ok = st == (last ? TW_MR_DATA_NACK : TW_MR_DATA_ACK);
        buf[i] = TWDR;
    }
    i2c_stop();
    return ok;
}
