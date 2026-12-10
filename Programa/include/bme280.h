#ifndef BME280_H_
#define BME280_H_
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int32_t  temperature;   /* centesimas de grado C */
    uint32_t pressure;      /* Pa */
    uint32_t humidity;      /* centesimas de %HR */
    bool     has_humidity;  /* false en un BMP280 */
} bme280_data_t;

bool bme280_init(void);
bool bme280_read(bme280_data_t *out);

#endif
