# TODO: pin digest: ubuntu:22.04@sha256:<digest>
FROM ubuntu:22.04

LABEL org.opencontainers.image.title="avr-toolchain" \
      org.opencontainers.image.description="Bare-metal AVR toolchain for ATmega2560"

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
        gcc-avr \
        binutils-avr \
        avr-libc \
        avrdude \
        make \
        git \
    && rm -rf /var/lib/apt/lists/*

# NOTE: non-root USER was tried but breaks bind-mount writes in CI
# (firmware job: Permission denied on main.o). Keep root for now.
# TODO: revisit with -u $(id -u):$(id -g) in docker run or chmod.
WORKDIR /work

CMD ["bash", "-lc", "avr-gcc --version | head -1; avrdude -v 2>&1 | head -1; make --version | head -1"]
