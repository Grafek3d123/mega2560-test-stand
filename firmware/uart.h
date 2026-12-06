#ifndef UART_H
#define UART_H

#include <avr/io.h>
#include <stdint.h>
#include <stdio.h>

/* Инициализация UART0 (он же USB-UART через ATmega16U2).
 * baud — 115200 для тестового стенда.
 * Подключает stdin/stdout к UART. */
void uart_init(uint32_t baud);

static inline void uart_putc(char c)
{
    while (!(UCSR0A & (1 << UDRE0)))
        ;
    UDR0 = (uint8_t)c;
}

static inline int uart_available(void)
{
    return (UCSR0A & (1 << RXC0)) ? 1 : 0;
}

/* Блокирующее чтение одного байта. */
static inline uint8_t uart_getc(void)
{
    while (!(UCSR0A & (1 << RXC0)))
        ;
    return UDR0;
}

void uart_puts(const char *s);
void uart_putl(uint32_t v);
void uart_puthex(uint8_t v);

#endif /* UART_H */