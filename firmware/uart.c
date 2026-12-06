#include "uart.h"
#include <avr/io.h>
#include <avr/pgmspace.h>

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

static int uart_putchar_stream(char c, FILE *stream)
{
    (void)stream;
    uart_putc(c);
    return 0;
}

static int uart_getchar_stream(FILE *stream)
{
    (void)stream;
    return (int)uart_getc();
}

static FILE uart_io = FDEV_SETUP_STREAM(uart_putchar_stream, uart_getchar_stream,
                                        _FDEV_SETUP_RW);

void uart_init(uint32_t baud)
{
    /* Двойная скорость (U2X) для точности 115200 при 16 МГц. */
    UCSR0A = (1 << U2X0);
    uint16_t ubrr = (uint16_t)(((F_CPU + 4UL * baud) / (8UL * baud)) - 1UL);

    UCSR0B = (1 << RXEN0) | (1 << TXEN0);
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00); /* 8N1 */
    UBRR0H = (uint8_t)(ubrr >> 8);
    UBRR0L = (uint8_t)(ubrr & 0xFF);

    stdout = stdin = &uart_io;
}

void uart_puts(const char *s)
{
    while (*s)
        uart_putc(*s++);
}

void uart_putl(uint32_t v)
{
    char buf[11];
    uint8_t i = 0;

    if (v == 0) {
        uart_putc('0');
        return;
    }
    while (v && i < sizeof(buf)) {
        buf[i++] = (char)('0' + (v % 10));
        v /= 10;
    }
    while (i)
        uart_putc(buf[--i]);
}

void uart_puthex(uint8_t v)
{
    static const char hex[] = "0123456789ABCDEF";
    uart_putc(hex[(v >> 4) & 0x0F]);
    uart_putc(hex[v & 0x0F]);
}