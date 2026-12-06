#include "selftest.h"
#include "uart.h"
#include <avr/io.h>
#include <avr/boot.h>
#include <avr/eeprom.h>
#include <avr/pgmspace.h>
#include <util/delay.h>\n\nextern uint32_t millis(void);
#include <string.h>

#define LED_PIN 7 /* PB7 = пин 13 на Mega2560 */

static void led_init(void)
{
    DDRB |= (1 << LED_PIN);
}

/* Тест 1: чтение сигнатуры чипа (должно быть 1E 98 01 для ATmega2560). */
static test_result_t test_signature(void)
{
    test_result_t r = { "SIGNATURE", 0, 0 };
    uint8_t b0 = boot_signature_byte_get(0x00);
    uint8_t b1 = boot_signature_byte_get(0x02);
    uint8_t b2 = boot_signature_byte_get(0x04);

    r.detail = ((uint32_t)b0 << 16) | ((uint32_t)b1 << 8) | b2;
    r.ok = (b0 == 0x1E && b1 == 0x98 && b2 == 0x01);
    return r;
}

/* Тест 2: RAM. Пишем/читаем несколько паттернов в статический буфер. */
static test_result_t test_ram(void)
{
    test_result_t r = { "RAM", 0, 0 };
    static uint8_t buf[4096];
    uint8_t patterns[] = { 0x00, 0xFF, 0xA5, 0x5A };
    uint8_t err = 0;

    for (uint8_t p = 0; p < sizeof(patterns); p++) {
        for (uint16_t i = 0; i < sizeof(buf); i++)
            buf[i] = patterns[p];
        for (uint16_t i = 0; i < sizeof(buf); i++) {
            if (buf[i] != patterns[p])
                err++;
        }
    }

    /* walking ones */
    for (uint16_t i = 0; i < sizeof(buf); i++)
        buf[i] = (uint8_t)(1 << (i & 7));
    for (uint16_t i = 0; i < sizeof(buf); i++) {
        if (buf[i] != (uint8_t)(1 << (i & 7)))
            err++;
    }

    r.detail = err;
    r.ok = (err == 0);
    return r;
}

/* Тест 3: EEPROM. Запись/чтение с восстановлением исходных значений. */
static test_result_t test_eeprom(void)
{
    test_result_t r = { "EEPROM", 0, 0 };
    uint8_t err = 0;

    for (uint8_t a = 0; a < 16; a++) {
        uint8_t val = (uint8_t)(a * 17 + 3);
        uint16_t addr = (uint16_t)(0x40 + a);
        uint8_t back;
        uint8_t old = eeprom_read_byte((uint8_t *)addr);

        eeprom_write_byte((uint8_t *)addr, val);
        back = eeprom_read_byte((uint8_t *)addr);
        if (back != val)
            err++;

        /* восстановить исходное значение */
        eeprom_write_byte((uint8_t *)addr, old);
    }

    r.detail = err;
    r.ok = (err == 0);
    return r;
}

/* Тест 4: GPIO. Переключаем пины PORTB и проверяем readback через PINB. */
static test_result_t test_gpio(void)
{
    test_result_t r = { "GPIO", 0, 0 };
    uint8_t err = 0;
    uint8_t ddrb_save = DDRB;
    uint8_t portb_save = PORTB;

    DDRB = 0xFF;
    for (uint8_t i = 0; i < 8; i++) {
        PORTB = (uint8_t)(1 << i);
        _delay_ms(1);
        if ((PINB & (1 << i)) == 0)
            err++;
        PORTB = 0;
        _delay_ms(1);
        if (PINB & (1 << i))
            err++;
    }

    /* восстановить состояние пинов */
    PORTB = portb_save;
    DDRB = ddrb_save;

    r.detail = err;
    r.ok = (err == 0);
    return r;
}

/* Тест 5: таймер. Проверяем величину прогресса TCNT0 за 10 мс. */
static test_result_t test_timer(void)
{
    test_result_t r = { "TIMER", 0, 0 };
    uint8_t before = TCNT0;
    _delay_ms(10);
    uint8_t after = TCNT0;
    uint8_t delta = (uint8_t)(after - before);
    r.detail = delta;
    r.ok = (delta >= 5 && delta <= 20);
    return r;
}
static void report(const test_result_t *r)
{
    uart_puts(r->name);
    uart_puts(": ");
    uart_puts(r->ok ? "PASS" : "FAIL");
    uart_puts(" (detail=");
    uart_putl(r->detail);
    uart_puts(")\r\n");
}

uint8_t selftest_run(void)
{
    test_result_t r;
    uint8_t fails = 0;

    led_init();
    uart_puts("--- SELFTEST START ---\r\n");

    r = test_signature(); report(&r); fails += !r.ok;
    r = test_ram();       report(&r); fails += !r.ok;
    r = test_eeprom();    report(&r); fails += !r.ok;
    r = test_gpio();      report(&r); fails += !r.ok;
    r = test_timer();     report(&r); fails += !r.ok;

    uart_puts(fails ? "--- SELFTEST: FAIL ---\r\n"
                    : "--- SELFTEST: PASS ---\r\n");
    return fails;
}