/* Controlador BME280 / BMP280. Compensacion segun las hojas de datos de Bosch */
#include <util/delay.h>
#include "bme280.h"
#include "i2c.h"

#define REG_CALIB_TP  0x88
#define REG_CALIB_H1  0xA1
#define REG_ID        0xD0
#define REG_RESET     0xE0
#define REG_CALIB_H2  0xE1
#define REG_CTRL_HUM  0xF2
#define REG_STATUS    0xF3
#define REG_CTRL_MEAS 0xF4
#define REG_CONFIG    0xF5
#define REG_DATA      0xF7

#define ID_BMP280 0x58
#define ID_BME280 0x60

static uint8_t addr;
static bool is_bme;

static uint16_t T1, P1;
static int16_t  T2, T3, P2, P3, P4, P5, P6, P7, P8, P9, H2, H4, H5;
static uint8_t  H1, H3;
static int8_t   H6;
static int32_t  t_fine;

static uint16_t le16(const uint8_t *p) { return (uint16_t)(p[0] | (p[1] << 8)); }

static bool read_calibration(void)
{
    uint8_t b[24];
    if (!i2c_read_regs(addr, REG_CALIB_TP, b, 24)) return false;
    T1 = le16(b);      T2 = le16(b + 2);  T3 = le16(b + 4);
    P1 = le16(b + 6);  P2 = le16(b + 8);  P3 = le16(b + 10);
    P4 = le16(b + 12); P5 = le16(b + 14); P6 = le16(b + 16);
    P7 = le16(b + 18); P8 = le16(b + 20); P9 = le16(b + 22);
    if (!is_bme) return true;

    if (!i2c_read_regs(addr, REG_CALIB_H1, &H1, 1)) return false;
    if (!i2c_read_regs(addr, REG_CALIB_H2, b, 7)) return false;
    H2 = le16(b);
    H3 = b[2];
    H4 = (int16_t)((int8_t)b[3] * 16 | (b[4] & 0x0F));
    H5 = (int16_t)((int8_t)b[5] * 16 | (b[4] >> 4));
    H6 = (int8_t)b[6];
    return true;
}

bool bme280_init(void)
{
    uint8_t id = 0, status;
    for (addr = 0x76; addr <= 0x77; addr++) {   /* segun el pin SDO */
        if (i2c_read_regs(addr, REG_ID, &id, 1) &&
            (id == ID_BME280 || id == ID_BMP280)) break;
    }
    if (addr > 0x77) return false;
    is_bme = (id == ID_BME280);

    if (!i2c_write_reg(addr, REG_RESET, 0xB6)) return false;
    _delay_ms(10);
    for (uint8_t i = 0; ; i++) {                /* espera copia de NVM */
        if (!i2c_read_regs(addr, REG_STATUS, &status, 1) || i > 50) return false;
        if (!(status & 0x01)) break;
        _delay_ms(2);
    }
    if (!read_calibration()) return false;

    if (is_bme && !i2c_write_reg(addr, REG_CTRL_HUM, 0x01)) return false;
    return i2c_write_reg(addr, REG_CONFIG, 0x00);   /* sin filtro IIR */
}

static int32_t comp_temperature(int32_t adc)
{
    int32_t v1 = (((adc >> 3) - ((int32_t)T1 << 1)) * (int32_t)T2) >> 11;
    int32_t d  = (adc >> 4) - (int32_t)T1;
    int32_t v2 = (((d * d) >> 12) * (int32_t)T3) >> 14;
    t_fine = v1 + v2;
    return (t_fine * 5 + 128) >> 8;
}

static uint32_t comp_pressure(int32_t adc)      /* resultado en Pa */
{
    int64_t v1 = (int64_t)t_fine - 128000;
    int64_t v2 = v1 * v1 * (int64_t)P6;
    v2 += (v1 * (int64_t)P5) * 131072;
    v2 += (int64_t)P4 * 34359738368LL;
    v1 = ((v1 * v1 * (int64_t)P3) >> 8) + (v1 * (int64_t)P2) * 4096;
    v1 = ((((int64_t)1 << 47) + v1) * (int64_t)P1) >> 33;
    if (v1 == 0) return 0;                      /* evita dividir entre 0 */
    int64_t p = 1048576 - adc;
    p = ((p * 2147483648LL - v2) * 3125) / v1;
    v1 = ((int64_t)P9 * (p >> 13) * (p >> 13)) >> 25;
    v2 = ((int64_t)P8 * p) >> 19;
    p = ((p + v1 + v2) >> 8) + (int64_t)P7 * 16;
    return (uint32_t)(p >> 8);                  /* Q24.8 -> Pa */
}

static uint32_t comp_humidity(int32_t adc)      /* centesimas de %HR */
{
    int32_t v = t_fine - 76800L;
    v = (((adc * 16384L - (int32_t)H4 * 1048576L - (int32_t)H5 * v) + 16384L) >> 15)
      * (((((((v * (int32_t)H6) >> 10) * (((v * (int32_t)H3) >> 11) + 32768L)) >> 10)
          + 2097152L) * (int32_t)H2 + 8192) >> 14);
    v -= ((((v >> 15) * (v >> 15)) >> 7) * (int32_t)H1) >> 4;
    if (v < 0) v = 0;
    if (v > 419430400L) v = 419430400L;
    return ((uint32_t)(v >> 12) * 100UL) >> 10; /* Q22.10 -> x100 */
}

bool bme280_read(bme280_data_t *out)
{
    uint8_t d[8], status, tries = 0;

    /* modo forzado, sobremuestreo x1 en T y P */
    if (!i2c_write_reg(addr, REG_CTRL_MEAS, 0x25)) return false;
    do {
        _delay_ms(10);
        if (!i2c_read_regs(addr, REG_STATUS, &status, 1) || ++tries > 10) return false;
    } while (status & 0x08);

    if (!i2c_read_regs(addr, REG_DATA, d, is_bme ? 8 : 6)) return false;

    int32_t adc_p = ((uint32_t)d[0] << 12) | ((uint32_t)d[1] << 4) | (d[2] >> 4);
    int32_t adc_t = ((uint32_t)d[3] << 12) | ((uint32_t)d[4] << 4) | (d[5] >> 4);

    out->temperature  = comp_temperature(adc_t);    /* primero: calcula t_fine */
    out->pressure     = comp_pressure(adc_p);
    out->has_humidity = is_bme;
    out->humidity     = is_bme ? comp_humidity(((uint16_t)d[6] << 8) | d[7]) : 0;
    return true;
}
