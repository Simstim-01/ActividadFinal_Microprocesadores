/*
 * Trama (cada 2 s):  $ENV,seq,temp_C,pres_hPa,hum_pct*CK\r\n
 * CK = XOR en hexadecimal de los caracteres entre '$' y '*'
 * hum_pct = NA si el sensor es BMP280.  Error: $ERR,SENSOR*CK
 */
#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/sleep.h>
#include <stdio.h>
#include <stdlib.h>
#include "bme280.h"
#include "i2c.h"
#include "usart.h"

#define PERIOD_S 2

static volatile uint8_t seconds;

ISR(TIMER1_COMPA_vect) { seconds++; }

static void timer1_init(void)               /* interrupcion cada 1 s */
{
    TCCR1A = 0;
    OCR1A  = 15624;                         /* 16 MHz / 1024 - 1 */
    TCCR1B = (1 << WGM12) | (1 << CS12) | (1 << CS10);
    TIMSK1 = (1 << OCIE1A);
}

static void send_frame(const char *body)
{
    uint8_t ck = 0;
    char tail[8];
    for (const char *p = body; *p; p++) ck ^= (uint8_t)*p;
    snprintf(tail, sizeof tail, "*%02X\r\n", ck);
    usart_transmit('$');
    usart_transmit_string(body);
    usart_transmit_string(tail);
}

/* Valor en centesimas -> texto con 2 decimales */
static void fmt_x100(char *dst, size_t n, int32_t v)
{
    int32_t a = labs(v);
    snprintf(dst, n, "%s%ld.%02ld", v < 0 ? "-" : "", a / 100, a % 100);
}

int main(void)
{
    DDRB |= (1 << PB5);                     /* LED de la tarjeta */
    usart_init();
    i2c_init();
    timer1_init();
    set_sleep_mode(SLEEP_MODE_IDLE);
    sei();

    bool ready = bme280_init();
    uint16_t seq = 0;

    while (1) {
        cli();
        if (seconds < PERIOD_S) {           /* duerme hasta la interrupcion */
            sleep_enable();
            sei();
            sleep_cpu();
            sleep_disable();
            continue;
        }
        seconds = 0;
        sei();

        bme280_data_t data;
        if (!ready) ready = bme280_init();
        if (ready) ready = bme280_read(&data);
        if (!ready) {
            send_frame("ERR,SENSOR");
            continue;
        }

        char t[12], p[12], h[12] = "NA", body[48];
        fmt_x100(t, sizeof t, data.temperature);
        fmt_x100(p, sizeof p, (int32_t)data.pressure);   /* Pa = hPa x100 */
        if (data.has_humidity) fmt_x100(h, sizeof h, (int32_t)data.humidity);
        snprintf(body, sizeof body, "ENV,%u,%s,%s,%s", seq++, t, p, h);
        send_frame(body);
        PINB = (1 << PB5);                  /* conmuta el LED */
    }
}
