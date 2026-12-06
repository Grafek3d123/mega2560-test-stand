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
static uint8_t uart1_echo = 0;
static uint8_t uart2_echo = 0;
static uint8_t uart3_echo = 0;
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

/* Timer0: CTC, 1 мс ровно: (OCR0A+1)*64/16e6 = 250*64/16e6 = 1 мс. */
ISR(TIMER0_COMPA_vect)
{
    g_millis++;
}

static void timer0_init(void)
{
    TCCR0A = (1 << WGM01);              /* CTC */
    TCCR0B = (1 << CS01) | (1 << CS00); /* prescaler 64 */
    OCR0A = 249;
    TIMSK0 = (1 << OCIE0A);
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
    uart_puts("CMDS: i=info s=self-test e=echo u=uart1-echo t=uart1-test 2=uart2-echo y=uart2-test 3=uart3-echo z=uart3-test a=i2c-echo K=i2c-test h=help\r\n");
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


/* ---------- Generic UART dispatch ---------- */
typedef struct {
    uint8_t *echo_flag;
    int (*available)(void);
    uint8_t (*get)(void);
    void (*put)(char);
    const char *name;
} uart_desc_t;

static uart_desc_t uarts[3] = {
    { &uart1_echo, uart1_available, uart1_getc, uart1_putc, "UART1" },
    { &uart2_echo, uart2_available, uart2_getc, uart2_putc, "UART2" },
    { &uart3_echo, uart3_available, uart3_getc, uart3_putc, "UART3" },
};

static void uart_toggle_echo(int idx)
{
    *uarts[idx].echo_flag = !*uarts[idx].echo_flag;
    uart_puts(uarts[idx].name);
    uart_puts(*uarts[idx].echo_flag ? " ECHO ON\r\n" : " ECHO OFF\r\n");
}

static void uart_run_test(int idx)
{
    const char *msg = "PING";
    uint32_t start = millis();
    char buf[32] = {0};
    uint8_t i, n = 0;
    uint8_t found = 0;

    for (i = 0; msg[i]; i++)
        uarts[idx].put(msg[i]);
    uarts[idx].put('\r');
    uarts[idx].put('\n');

    while (millis() - start < 1000) {
        if (uarts[idx].available()) {
            char c = (char)uarts[idx].get();
            if (n < 31)
                buf[n++] = c;
            /* search for PING in stream */
            if (n >= 4) {
                for (uint8_t j = 0; j + 3 < n; j++) {
                    if (buf[j] == 'P' && buf[j+1] == 'I' &&
                        buf[j+2] == 'N' && buf[j+3] == 'G') {
                        found = 1;
                        break;
                    }
                }
            }
            if (found)
                break;
        }
    }

    uart_puts(uarts[idx].name);
    if (found) {
        uart_puts(" TEST: PASS\r\n");
    } else {
        uart_puts(" TEST: FAIL (rx=");
        uart_putl(n);
        uart_puts(")\r\n");
    }
}


/* ---------- I2C (TWI) helpers (pins 20=SDA,21=SCL) ---------- */
static volatile uint8_t i2c_echo_mode = 0;
static volatile uint8_t i2c_last = 0;

static void i2c_init(void)
{
    /* internal pull-ups on SDA (PD1) and SCL (PD0) */
    PORTD |= (1 << PD0) | (1 << PD1);
    DDRD &= ~((1 << PD0) | (1 << PD1));
    TWBR = 72; /* ~100 kHz at 16 MHz */
    TWSR = 0;
}

static void i2c_stop(void)
{
    TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWSTO);
}

static uint8_t i2c_start(uint8_t addr)
{
    TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);
    while (!(TWCR & (1 << TWINT)))
        ;
    TWDR = addr;
    TWCR = (1 << TWINT) | (1 << TWEN);
    while (!(TWCR & (1 << TWINT)))
        ;
    return (TWSR & 0xF8);
}

static uint8_t i2c_write(uint8_t data)
{
    TWDR = data;
    TWCR = (1 << TWINT) | (1 << TWEN);
    while (!(TWCR & (1 << TWINT)))
        ;
    return (TWSR & 0xF8);
}

static uint8_t i2c_read_nack(void)
{
    TWCR = (1 << TWINT) | (1 << TWEN);
    while (!(TWCR & (1 << TWINT)))
        ;
    return TWDR;
}

int main(void)
{
    uint8_t bo_reset = (MCUSR & (1 << BORF)) ? 1 : 0;
    MCUSR = 0;
    g_bo_reset = bo_reset;

    uint8_t echo_mode = 0;
    uint32_t last_beat = 0;

    uart_init(BAUD);
    uart1_init();
    uart2_init();
    i2c_init();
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
                case 'u': case 'U': uart_toggle_echo(0); break;
                case 't': case 'T': uart_run_test(0); break;
                case '2': uart_toggle_echo(1); break;
                case 'y': case 'Y': uart_run_test(1); break;
                case '3': uart_toggle_echo(2); break;
                case 'z': case 'Z': uart_run_test(2); break;
                case 'a': case 'A':
                    i2c_echo_mode = !i2c_echo_mode;
                    if (i2c_echo_mode) {
                        TWAR = (0x08 << 1);
                        TWCR = (1 << TWEN) | (1 << TWEA) | (1 << TWINT);
                    }
                    uart_puts(i2c_echo_mode ? "I2C ECHO ON\r\n" : "I2C ECHO OFF\r\n");
                    break;
                case 'K': {
                    const char *msg = "PING";
                    uint8_t ok = 1;
                    for (uint8_t k = 0; msg[k]; k++) {
                        if (i2c_start(0x08 << 1) != 0x18) { ok = 0; break; }
                        if (i2c_write((uint8_t)msg[k]) != 0x28) { ok = 0; break; }
                        i2c_stop();
                        _delay_ms(5);
                        if (i2c_start((0x08 << 1) | 1) != 0x40) { ok = 0; break; }
                        uint8_t rb = i2c_read_nack();
                        i2c_stop();
                        if (rb != (uint8_t)msg[k]) { ok = 0; break; }
                        _delay_ms(5);
                    }
                    uart_puts(ok ? "I2C TEST: PASS\r\n" : "I2C TEST: FAIL\r\n");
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

        /* I2C slave echo mode */
        if (i2c_echo_mode) {
            if (TWCR & (1 << TWINT)) {
                uint8_t st = TWSR & 0xF8;
                if (st == 0x60) {
                    TWCR = (1 << TWEN) | (1 << TWEA) | (1 << TWINT);
                    while (!(TWCR & (1 << TWINT)))
                        ;
                    i2c_last = TWDR;
                    TWCR = (1 << TWEN) | (1 << TWEA) | (1 << TWINT);
                } else if (st == 0xA8) {
                    TWDR = i2c_last;
                    TWCR = (1 << TWEN) | (1 << TWINT);
                    while (!(TWCR & (1 << TWINT)))
                        ;
                    TWCR = (1 << TWEN) | (1 << TWEA) | (1 << TWINT);
                } else {
                    TWCR = (1 << TWEN) | (1 << TWEA) | (1 << TWINT);
                }
            }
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