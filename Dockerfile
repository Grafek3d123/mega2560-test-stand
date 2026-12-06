# Минимальный образ с bare-metal AVR toolchain.
# Содержит только компилятор/линкер/прошивальщик, без Arduino/PlatformIO.
FROM ubuntu:22.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
        gcc-avr \
        binutils-avr \
        avr-libc \
        avrdude \
        make \
        git \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /work

# По умолчанию просто показывает версии; сборка запускается командой make.
CMD ["bash", "-lc", "avr-gcc --version | head -1; avrdude -v 2>&1 | head -1; make --version | head -1"]