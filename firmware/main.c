#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/pgmspace.h>
#include <avr/wdt.h>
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
static uint8_t g_bo_reset = 0;

/* ---------- UART2 helpers (Serial2, pins 16/17) ---------- */
#define UART2_BUF 64
static volatile uint8_t u2buf[UART2_BUF];
static volatile uint8_t u2head = 0;
static volatile uint8_t u2tail = 0;

ISR(USART2_RX_vect)
{
    uint8_t c = UDR2;
    uint8_t next = (uint8_t)((u2head + 1) % UART2_BUF);
    if (next != u2tail) {
        u2buf[u2head] = c;
        u2head = next;
    }
}

static void uart2_init(void)
{
    UCSR2A = (1 << U2X2);
    uint16_t ubrr = (uint16_t)(((F_CPU + 4UL * BAUD) / (8UL * BAUD)) - 1UL);
    UCSR2B = (1 << RXEN2) | (1 << TXEN2) | (1 << RXCIE2);
    UCSR2C = (1 << UCSZ21) | (1 << UCSZ20);
    UBRR2H = (uint8_t)(ubrr >> 8);
    UBRR2L = (uint8_t)(ubrr & 0xFF);
}

static void uart2_putc(char c)
{
    while (!(UCSR2A & (1 << UDRE2)))
        ;
    UDR2 = (uint8_t)c;
}

static int uart2_available(void) { return (u2head != u2tail); }
static uint8_t uart2_getc(void)
{
    while (u2head == u2tail)
        ;
    uint8_t c = u2buf[u2tail];
    u2tail = (uint8_t)((u2tail + 1) % UART2_BUF);
    return c;
}

/* ---------- UART3 helpers (Serial3, pins 14/15) ---------- */
#define UART3_BUF 64
static volatile uint8_t u3buf[UART3_BUF];
static volatile uint8_t u3head = 0;
static volatile uint8_t u3tail = 0;

ISR(USART3_RX_vect)
{
    uint8_t c = UDR3;
    uint8_t next = (uint8_t)((u3head + 1) % UART3_BUF);
    if (next != u3tail) {
        u3buf[u3head] = c;
        u3head = next;
    }
}

static void uart3_init(void)
{
    UCSR3A = (1 << U2X3);
    uint16_t ubrr = (uint16_t)(((F_CPU + 4UL * BAUD) / (8UL * BAUD)) - 1UL);
    UCSR3B = (1 << RXEN3) | (1 << TXEN3) | (1 << RXCIE3);
    UCSR3C = (1 << UCSZ31) | (1 << UCSZ30);
    UBRR3H = (uint8_t)(ubrr >> 8);
    UBRR3L = (uint8_t)(ubrr & 0xFF);
}

static void uart3_putc(char c)
{
    while (!(UCSR3A & (1 << UDRE3)))
        ;
    UDR3 = (uint8_t)c;
}

static int uart3_available(void) { return (u3head != u3tail); }
static uint8_t uart3_getc(void)
{
    while (u3head == u3tail)
        ;
    uint8_t c = u3buf[u3tail];
    u3tail = (uint8_t)((u3tail + 1) % UART3_BUF);
    return c;
}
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
    if (g_bo_reset)
        uart_puts("WARNING: brown-out reset detected\r\n");
    uart_puts("F_CPU=");
    uart_putl(F_CPU);
    uart_puts(" BAUD=");
    uart_putl(BAUD);
    uart_puts("\r\n");
}

static void cmd_help(void)
{
    uart_puts("CMDS: i=info s=self-test e=echo u=uart1-echo t=uart1-test 2=uart2-echo y=uart2-test 3=uart3-echo z=uart3-test h=help\r\n");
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
    uint8_t bo_reset = (MCUSR & (1 << BORF)) ? 1 : 0;
    MCUSR = 0;
    g_bo_reset = bo_reset;

    uint8_t echo_mode = 0;
    uint8_t uart1_echo = 0;
    uint8_t uart2_echo = 0;
    uint8_t uart3_echo = 0;
    uint32_t last_beat = 0;

    uart_init(BAUD);
    uart1_init();
    uart2_init();
    uart3_init();
    timer0_init();
    wdt_enable(WDTO_2S);
    sei();

    banner();
    cmd_help();

    for (;;) {
        wdt_reset();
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
                case '2': {
                    /* toggle echo or test? use '2' for echo, 'T2' not possible; use '2' echo, 'w' test uart2 */
                    uart2_echo = !uart2_echo;
                    uart_puts(uart2_echo ? "UART2 ECHO ON\r\n"
                                         : "UART2 ECHO OFF\r\n");
                    break;
                }
                case '3': {
                    uart3_echo = !uart3_echo;
                    uart_puts(uart3_echo ? "UART3 ECHO ON\r\n"
                                         : "UART3 ECHO OFF\r\n");
                    break;
                }
                case 'y': case 'Y': { /* test uart2 */
                    const char *msg = "PING";
                    uint32_t start = millis();
                    char buf[8] = {0};
                    uint8_t idx = 0;
                    for (uint8_t i = 0; msg[i]; i++)
                        uart2_putc(msg[i]);
                    uart2_putc('\r');
                    uart2_putc('\n');
                    while (millis() - start < 1000) {
                        if (uart2_available()) {
                            char c = (char)uart2_getc();
                            if (idx < 7)
                                buf[idx++] = c;
                            if (idx >= 4 && buf[0]=='P' && buf[1]=='I' &&
                                buf[2]=='N' && buf[3]=='G')
                                break;
                        }
                    }
                    if (idx >= 4 && buf[0]=='P' && buf[1]=='I' &&
                        buf[2]=='N' && buf[3]=='G') {
                        uart_puts("UART2 TEST: PASS\r\n");
                    } else {
                        uart_puts("UART2 TEST: FAIL (rx=");
                        uart_putl(idx);
                        uart_puts(")\r\n");
                    }
                    break;
                }
                case 'z': case 'Z': { /* test uart3 */
                    const char *msg = "PING";
                    uint32_t start = millis();
                    char buf[8] = {0};
                    uint8_t idx = 0;
                    for (uint8_t i = 0; msg[i]; i++)
                        uart3_putc(msg[i]);
                    uart3_putc('\r');
                    uart3_putc('\n');
                    while (millis() - start < 1000) {
                        if (uart3_available()) {
                            char c = (char)uart3_getc();
                            if (idx < 7)
                                buf[idx++] = c;
                            if (idx >= 4 && buf[0]=='P' && buf[1]=='I' &&
                                buf[2]=='N' && buf[3]=='G')
                                break;
                        }
                    }
                    if (idx >= 4 && buf[0]=='P' && buf[1]=='I' &&
                        buf[2]=='N' && buf[3]=='G') {
                        uart_puts("UART3 TEST: PASS\r\n");
                    } else {
                        uart_puts("UART3 TEST: FAIL (rx=");
                        uart_putl(idx);
                        uart_puts(")\r\n");
                    }
                    break;
                }
                default: break;
                }
            }
        }

        /* UART1 echo mode */
        if (uart1_echo && uart1_available()) {
            uart1_putc((char)uart1_getc());
        }
        if (uart2_echo && uart2_available()) {
            uart2_putc((char)uart2_getc());
        }
        if (uart3_echo && uart3_available()) {
            uart3_putc((char)uart3_getc());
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