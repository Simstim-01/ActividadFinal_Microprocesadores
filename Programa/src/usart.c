#include <avr/io.h>
#include "usart.h"

void usart_init(void)
{
    UCSR0A = (1 << U2X0);                    /* doble velocidad */
    UBRR0H = 0;
    UBRR0L = 207;                            /* 9600 baudios a 16 MHz */
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);  /* 8N1 */
    UCSR0B = (1 << TXEN0);                   /* solo transmision */
}

void usart_transmit(uint8_t data)
{
    while (!(UCSR0A & (1 << UDRE0))) { }
    UDR0 = data;
}

void usart_transmit_string(const char *s)
{
    while (*s) usart_transmit(*s++);
}
