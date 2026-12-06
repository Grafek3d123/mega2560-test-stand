# Changelog

## [0.0.1] - 2026-12-06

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