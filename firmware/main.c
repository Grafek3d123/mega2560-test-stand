#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/pgmspace.h>
#include <util/delay.h>
#include <stdio.h>
#include <string.h>
#include "uart.h"
#include "selftest.h"
#include "version.h"

#ifndef F_CPU
#define F_CPU 16000000UL
#endif
#define BAUD 115200

#define LED_PIN 7 /* PB7 = пин 13 */

static volatile uint32_t g_millis = 0;

/* ---------- UART1 helpers (Serial1, pins 18/19) ---------- */
#define UART1_BUF 64
static volatile uint8_t u1buf[UART1_BUF];
static volatile uint8_t u1head = 0;
static volatile uint8_t u1tail = 0;

ISR(USART1_RX_vect)
{
    uint8_t c = UDR1;
    uint8_t next = (uint8_t)((u1head + 1) % UART1_BUF);
    if (next != u1tail) {
        u1buf[u1head] = c;
        u1head = next;
    }
}

static void uart1_init(void)
{
    UCSR1A = (1 << U2X1);
    uint16_t ubrr = (uint16_t)(((F_CPU + 4UL * BAUD) / (8UL * BAUD)) - 1UL);
    UCSR1B = (1 << RXEN1) | (1 << TXEN1) | (1 << RXCIE1);
    UCSR1C = (1 << UCSZ11) | (1 << UCSZ10);
    UBRR1H = (uint8_t)(ubrr >> 8);
    UBRR1L = (uint8_t)(ubrr & 0xFF);
}

static void uart1_putc(char c)
{
    while (!(UCSR1A & (1 << UDRE1)))
        ;
    UDR1 = (uint8_t)c;
}

static int uart1_available(void)
{
    return (u1head != u1tail);
}

static uint8_t uart1_getc(void)
{
    while (u1head == u1tail)
        ;
    uint8_t c = u1buf[u1tail];
    u1tail = (uint8_t)((u1tail + 1) % UART1_BUF);
    return c;
}

/* Timer0: прерывание по переполнению ~ каждые 1 мс при /64. */
ISR(TIMER0_OVF_vect)
{
    g_millis++;
}

static void timer0_init(void)
{
    TCCR0A = 0;
    TCCR0B = (1 << CS01) | (1 << CS00); /* prescaler 64 */
    TIMSK0 = (1 << TOIE0);
    g_millis = 0;
}

static uint32_t millis(void)
{
    uint32_t m;
    uint8_t s = SREG;
    cli();
    m = g_millis;
    SREG = s;
    return m;
}

static void led_init(void)
{
    DDRB |= (1 << LED_PIN);
}

static void banner(void)
{
    uart_puts("\r\n=== MEGA2560 R3 TEST v1.0 ===\r\n");
    uart_puts("FW: ");
    uart_puts(FW_VERSION);
    uart_puts(" (");
    uart_puts(GIT_HASH);
    uart_puts(")\r\n");
    uart_puts("F_CPU=");
    uart_putl(F_CPU);
    uart_puts(" BAUD=");
    uart_putl(BAUD);
    uart_puts("\r\n");
}

static void cmd_help(void)
{
    uart_puts("CMDS: i=info  s=self-test  e=echo  u=uart1-echo  t=uart1-test  h=help\r\n");
}

static void cmd_info(void)
{
    uart_puts("ID: MEGA2560R3\r\n");
    uart_puts("FW: ");
    uart_puts(FW_VERSION);
    uart_puts(" (");
    uart_puts(GIT_HASH);
    uart_puts(")\r\n");
    uart_puts("SIG: 1E 98 01\r\n");
    uart_puts("FLASH: 262144  SRAM: 8192  EEPROM: 4096\r\n");
    uart_puts("UPTIME(ms): ");
    uart_putl(millis());
    uart_puts("\r\n");
}

int main(void)
{
    uint8_t echo_mode = 0;
    uint8_t uart1_echo = 0;
    uint32_t last_beat = 0;

    uart_init(BAUD);
    uart1_init();
    timer0_init();
    led_init();
    sei();

    banner();
    cmd_help();

    for (;;) {
        /* приём команды/эха */
        if (uart_available()) {
            uint8_t c = uart_getc();

            if (echo_mode && c != '\r' && c != '\n')
                uart_putc((char)c);

            if (c == '\r' || c == '\n') {
                if (echo_mode)
                    uart_puts("\r\n");
            } else {
                switch (c) {
                case 'i': case 'I': cmd_info(); break;
                case 's': case 'S': selftest_run(); break;
                case 'e': case 'E':
                    echo_mode = !echo_mode;
                    uart_puts(echo_mode ? "ECHO ON\r\n"
                                        : "ECHO OFF\r\n");
                    break;
                case 'u': case 'U':
                    uart1_echo = !uart1_echo;
                    uart_puts(uart1_echo ? "UART1 ECHO ON\r\n"
                                         : "UART1 ECHO OFF\r\n");
                    break;
                case 't': case 'T': {
                    const char *msg = "PING";
                    uint8_t ok = 1;
                    for (uint8_t i = 0; msg[i]; i++)
                        uart1_putc(msg[i]);
                    uart1_putc('\r');
                    uart1_putc('\n');
                    /* wait for reply */
                    uint32_t start = millis();
                    char buf[8] = {0};
                    uint8_t idx = 0;
                    while (millis() - start < 1000) {
                        if (uart1_available()) {
                            char c = (char)uart1_getc();
                            if (idx < 7)
                                buf[idx++] = c;
                            if (idx >= 4 && buf[0]=='P' && buf[1]=='I' &&
                                buf[2]=='N' && buf[3]=='G')
                                break;
                        }
                    }
                    if (idx >= 4 && buf[0]=='P' && buf[1]=='I' &&
                        buf[2]=='N' && buf[3]=='G') {
                        uart_puts("UART1 TEST: PASS\r\n");
                    } else {
                        uart_puts("UART1 TEST: FAIL (rx=");
                        uart_putl(idx);
                        uart_puts(" data=");
                        for (uint8_t i = 0; i < idx; i++)
                            uart_putc(buf[i]);
                        uart_puts(")\r\n");
                    }
                    break;
                }
                case 'h': case 'H': case '?': cmd_help(); break;
                default: break;
                }
            }
        }

        /* UART1 echo mode */
        if (uart1_echo && uart1_available()) {
            uart1_putc((char)uart1_getc());
        }

        /* heartbeat: раз в секунду мигаем и печатаем счётчик */
        if (millis() - last_beat >= 1000) {
            last_beat += 1000;
            PINB |= (1 << LED_PIN);
            uart_puts("HB ");
            uart_putl(millis());
            uart_puts("\r\n");
        }
    }

    return 0;
}