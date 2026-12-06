# Минимальный образ с bare-metal AVR toolchain.
# Содержит только компилятор/линкер/прошивальщик, без Arduino/PlatformIO.
#
# TODO: пиннинг по digest (заменить ubuntu:22.04 на ubuntu@sha256:…):
#   docker pull ubuntu:22.04
#   echo ubuntu:22.04@$(docker inspect --format='{{.Id}}' ubuntu:22.04)
#   Для надёжности supply-chain можно добавить base image pinning в CI.
FROM ubuntu:22.04

LABEL org.opencontainers.image.title="AVR Toolchain" \
      org.opencontainers.image.description="Minimal Docker image for bare-metal AVR development" \
      org.opencontainers.image.source="https://github.com/001-Mega2560_BSP" \
      org.opencontainers.image.vendor="Mega2560 Test Stand"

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