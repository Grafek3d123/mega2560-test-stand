# TODO: pin digest: ubuntu:22.04@sha256:<digest>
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

# Non-root user for safer builds. /work is the mount point for firmware.
RUN useradd -m -u 1000 builder && mkdir -p /work && chown builder:builder /work
USER builder
WORKDIR /work

CMD ["bash", "-lc", "avr-gcc --version | head -1; avrdude -v 2>&1 | head -1; make --version | head -1"]