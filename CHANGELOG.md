# Changelog

## [0.0.2] — 2026-12-06

### Security & CI
- **Supply-chain pinning**: сторонние GitHub Actions закреплены по полному commit SHA (защита от force-push тегов, CVE-2026-33634)
- **Trivy scan блокирующий**: `exit-code: 1` — merge невозможен при CRITICAL/HIGH
- **SBOM как artifact**: `sbom.spdx.json` сохраняется в артефактах CI
- **Фирмварь как artifact**: `mega_test.hex` и `mega_test.elf` сохраняются в артефактах CI
- **Минимальные привилегии**: `permissions: contents: read` на workflow-уровне
- **Статический анализ C**: cppcheck (warning + performance + portability) в CI
- **Линтинг Python**: ruff (correctness rules) + py_compile в CI
- **Dependabot**: автообновление actions, docker, pip каждую неделю
- **OCI labels**: Docker-образ помечен metadata

### Documentation
- Полностью переработан README: архитектура, сборка, команды, стенд, безопасность
- Создан `SECURITY.md`: политика безопасности, supply-chain, инцидент Trivy
- Создан `host/requirements.txt`: зафиксирована зависимость `pyserial`

### Fixes
- Починен `host/test_stand.py`: обрыв `main()`, неправильный отступ, `NameError`
- Починен `host/test_core.py`: мёртвый код, отсутствующая `run_uart_test`
- Исправлен импорт `board_profiles` в `test_stand.py`

## [0.0.1] — 2026-12-06

### Added
- Bare-metal firmware for ATmega2560 (Arduino Mega 2560 R3)
- UART0 console (115200 8N1) with commands: info, self-test, echo, UART1 echo/test
- Self-test: signature, RAM, EEPROM, GPIO readback
- UART1 interrupt-driven ring buffer and loopback test
- Heartbeat on LED and UART
- Host test tools: test_board, test_stand (watch mode), test_core, test_idempotency
- JSON/CSV reporting for test results
- Docker build for AVR toolchain
- CI workflow (GitHub Actions)
- Documentation (README, HIL plan)