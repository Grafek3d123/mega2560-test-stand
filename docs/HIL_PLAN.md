# HIL plan (hardware-in-the-loop)

Physical fixture needed:
- Pogo-pin bed for USB, UART0, RESET, power pins.
- Programmable power supply with current measurement (e.g. 5 V, 0-500 mA).
- Relay/MOSFET to power-cycle the board under test.
- A "golden" Mega2560 connected TX/RX to DUT for loopback test.
- Host script controls power, flashes, runs self-test, measures current.

Software hooks:
- Firmware reports current draw? (optional ADC on A0 with shunt)
- Host verifies current within limits and loopback echo.