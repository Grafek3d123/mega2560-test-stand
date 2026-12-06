# Makefile для bare-metal прошивки ATmega2560 (Arduino Mega 2560 R3).
# Требует: avr-gcc, avr-libc, avrdude. Без Arduino IDE и фреймворков.

MCU      = atmega2560
F_CPU    = 16000000UL
BAUD     = 115200
FW_VERSION ?= 0.0.3
PORT     ?= COM3
PROGRAMMER ?= wiring

CC       = avr-gcc
OBJCOPY  = avr-objcopy
SIZE     = avr-size
AVRDUDE  = avrdude

GIT_HASH ?= $(shell git rev-parse --short HEAD 2>/dev/null || echo nogit)

CFLAGS   = -mmcu=$(MCU) -DF_CPU=$(F_CPU) -DFW_VERSION=\"$(FW_VERSION)\" -DGIT_HASH=\"$(GIT_HASH)\" -Os -Wall -Wextra -Werror -std=c99
LDFLAGS  = -mmcu=$(MCU)

TARGET   = mega_test
SRCS     = main.c uart.c selftest.c
OBJS     = $(SRCS:.c=.o)
HEX      = $(TARGET).hex

all: $(HEX)

$(TARGET).elf: $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

$(HEX): $(TARGET).elf
	$(OBJCOPY) -O ihex -R .eeprom $< $@
	$(SIZE) $<

flash: $(HEX)
	$(AVRDUDE) -c $(PROGRAMMER) -p $(MCU) -P $(PORT) -b $(BAUD) \
		-U flash:w:$(HEX):i

version:
	@echo "FW_VERSION=$(FW_VERSION) GIT_HASH=$(GIT_HASH)"

check:
	@command -v $(CC) >/dev/null 2>&1 || { echo "missing $(CC)"; exit 1; }
	@command -v $(AVRDUDE) >/dev/null 2>&1 || { echo "missing $(AVRDUDE)"; exit 1; }
	@echo "toolchain ok"

clean:
	$(RM) $(OBJS) $(TARGET).elf $(HEX)

.PHONY: all flash clean