#ifndef SELFTEST_H
#define SELFTEST_H

#include <stdint.h>

/* Атомарное чтение millis() (реализовано в main.c). */
uint32_t millis(void);

/* Атомарное чтение millis() (реализовано в main.c). */
uint32_t millis(void);

/* Результат одного теста. */
typedef struct {
    const char *name;
    uint8_t ok;          /* 1 = PASS, 0 = FAIL */
    uint32_t detail;     /* доп. число (например, счётчик ошибок) */
} test_result_t;

/* Полный прогон self-test. Возвращает число упавших тестов (0 = всё ок). */
uint8_t selftest_run(void);

#endif /* SELFTEST_H */