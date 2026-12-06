# 001-Mega2560_BSP

Bare-metal ATmega2560 test firmware and automated test stand.

## 📋 Содержание

- [Описание](#описание)
- [Архитектура](#архитектура)
- [Сборка](#сборка)
- [Прошивка платы](#прошивка-платы)
- [Команды UART-консоли](#команды-uart-консоли)
- [Host-инструменты](#host-инструменты)
- [CI / Безопасность](#ci--безопасность)
- [Структура](#структура)

---

## Описание

Прошивка и тестовый стенд для платы **Arduino Mega 2560 R3** на базе **ATmega2560**.
Стек: `avr-gcc` + `avr-libc` — **без Arduino IDE, без PlatformIO, без зависимостей**.

**Прошивка** (`firmware/`):

| Модуль | Назначение |
|---|---|
| `uart` | Инициализация UART0 (USB-UART), `stdin`/`stdout` через `stdio.h` |
| `selftest` | Самодиагностика: сигнатура чипа, RAM, EEPROM, GPIO, таймер |
| `main` | 4 UART-канала (UART0–3), кольцевые буферы, ISR-приём, heartbeat |

**Host-инструменты** (`host/`):

| Скрипт | Назначение |
|---|---|
| `test_board.py` | Прошить + запустить self-test на одной плате |
| `test_stand.py` | Пакетный прогон по списку портов или **watch-режим** (автодетект подключения) |
| `test_all_uart.py` | Loopback-тест всех 3-х дополнительных UART (нужны 2 платы) |
| `test_idempotency.py` | Двойной прогон для проверки стабильности |

---

## Архитектура

```
┌──────────────────────────────────────────────────────────────┐
│                     GitHub Actions (CI)                        │
│  ┌──────────────┐  ┌──────────────┐  ┌────────────────────┐  │
│  │ firmware     │  │ security     │  │ lint-host          │  │
│  │ build + .hex │  │ SBOM + Trivy │  │ ruff + py_compile  │  │
│  │ (.elf)       │  │ (exit-code 1)│  │ cppcheck           │  │
│  └──────┬───────┘  └──────────────┘  └────────────────────┘  │
└─────────┼────────────────────────────────────────────────────┘
          │
┌─────────┼────────────────────────────────────────────────────┐
│         ▼  Docker (avr-toolchain)                            │
│  ubuntu:22.04 + gcc-avr + avr-libc + avrdude + make         │
│  SBOM (SPDX) ← Trivy scan → artifacts (.hex, .elf)          │
└─────────┼────────────────────────────────────────────────────┘
          │
┌─────────┼────────────────────────────────────────────────────┐
│         ▼  Физический стенд                                  │
│  ┌──────────────┐  ┌────────────────────┐                    │
│  │ ATmega2560   │  │ Host (Python 3)    │                    │
│  │   USB-UART   │──│ avrdude + pyserial │                    │
│  │   (COMx)     │  │ test_stand.py      │                    │
│  └──────────────┘  └────────────────────┘                    │
└──────────────────────────────────────────────────────────────┘
```

**Точки связи:**
- **UART0** (115200 8N1) — USB-UART через ATmega16U2 → COM-порт на хосте.
- **UART1** (pins 18/19), **UART2** (pins 16/17), **UART3** (pins 14/15) — дополнительные каналы с ISR-приёмом и кольцевым буфером 64 байта.

---

## Сборка

### Локально

```bash
# Проверка инструментария
cd firmware && make check

# Сборка
make all

# Результат
ls mega_test.hex mega_test.elf
```

### Docker

```bash
docker build -t avr-toolchain .
docker run --rm -v "$PWD/firmware:/work" -w /work avr-toolchain make all
```

### GitHub Actions

Каждый `push` / `pull_request` автоматически запускает:
- ✅ Сборка прошивки
- ✅ Генерация SBOM (SPDX)
- ✅ Сканирование уязвимостей (Trivy, блокирующий exit-code)
- ✅ Статический анализ (ruff для Python, cppcheck для C)

---

## Прошивка платы

```bash
# По умолчанию: COM3, программатор wiring
cd firmware && make flash

# Явный порт и программатор
make flash PORT=/dev/ttyUSB0 PROGRAMMER=usbasp

# Явная версия прошивки
make flash FW_VERSION=1.0.0
```

---

## Команды UART-консоли

| Команда | Описание |
|---|---|
| `i` | Информация: версия, сигнатура, flash/sram, uptime |
| `s` | Полный self-test |
| `e` | Toggle echo mode |
| `u` / `t` | UART1 echo / UART1 loopback test |
| `2` / `y` | UART2 echo / UART2 loopback test |
| `3` / `z` | UART3 echo / UART3 loopback test |
| `h` | Эта справка |

---

## Host-инструменты

### Установка зависимостей

```bash
pip install -r host/requirements.txt
```

### Прогон одной платы

```bash
python host/test_board.py COM3
python host/test_board.py COM3 --json          # JSON-вывод
python host/test_board.py COM3 --no-flash      # без прошивки
```

### Пакетный режим (watch)

```bash
python host/test_stand.py --watch
python host/test_stand.py COM1 COM2 COM3       # явный список
python host/test_stand.py --watch --all-vid     # без фильтра VID/PID
```

### Loopback-тест всех UART (нужны 2 платы)

```bash
# ECHO=COM4, TEST=COM5 (хардкод в скрипте)
python host/test_all_uart.py
```

---

## CI / Безопасность

| Контроль | Значение |
|---|---|
| Supply-chain pinning | SHA для сторонних actions, Dependabot для всего |
| Протокол компрометации | [SECURITY.md](SECURITY.md) |
| SBOM | SPDX-файл, сохраняется как artifact CI |
| Scan | Trivy, блокирует merge при CRITICAL/HIGH |
| Статический анализ | cppcheck (C), ruff (Python) |

---

## Структура

```
.
├── firmware/                    # Прошивка ATmega2560
│   ├── Makefile                 # Сборка avr-gcc + avrdude
│   ├── main.c                   # Точка входа, UART1-3, heartbeat
│   ├── uart.c / uart.h          # HAL для UART0 (USB-UART)
│   ├── selftest.c / selftest.h  # Самодиагностика чипа
│   └── version.h                # Версия + git hash
├── host/                        # Host-инструменты
│   ├── requirements.txt         # Python-зависимости
│   ├── test_core.py             # Базовая логика (flash, selftest, UART)
│   ├── test_board.py            # CLI: одна плата
│   ├── test_stand.py            # CLI: пакетный + watch-режим
│   ├── test_all_uart.py         # Loopback: все UART
│   ├── test_idempotency.py      # Стабильность: двойной прогон
│   └── board_profiles.py        # Профили плат (VID/PID)
├── docs/
│   └── HIL_PLAN.md              # Hardware-in-the-loop план
├── .github/
│   ├── workflows/build.yml      # CI: сборка, SBOM, Trivy, lint
│   └── dependabot.yml           # Автообновление зависимостей
├── Dockerfile                   # AVR toolchain контейнер
├── SECURITY.md                  # Политика безопасности
├── CHANGELOG.md                 # История версий
└── README.md                    # Этот файл
```


## Dev notes
- Run Python scripts as python host/script.py, not heredoc.
- Ensure no stray PY line at end of .py files.
- Check with: Select-String -Path host\*.py -Pattern '^PY$'.

