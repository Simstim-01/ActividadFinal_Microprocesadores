#ifndef USART_H_
#define USART_H_
#include <stdint.h>

void usart_init(void);                       /* 9600 8N1 */
void usart_transmit(uint8_t data);
void usart_transmit_string(const char *s);

#endif
