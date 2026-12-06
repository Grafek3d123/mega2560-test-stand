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
    uart_puts("CMDS: i=info  s=self-test  e=echo-mode  h=help\r\n");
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
    uint32_t last_beat = 0;

    uart_init(BAUD);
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
                case 'h': case 'H': case '?': cmd_help(); break;
                default: break;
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