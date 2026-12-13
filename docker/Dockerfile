FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive

# Install core build tools
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    make \
    cmake \
    ninja-build \
    git \
    python3 \
    python3-pyelftools \
    && rm -rf /var/lib/apt/lists/*

# Install ARM Embedded Toolchain
RUN apt-get update && apt-get install -y --no-install-recommends \
    gcc-arm-none-eabi \
    binutils-arm-none-eabi \
    libnewlib-arm-none-eabi \
    libstdc++-arm-none-eabi-newlib \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /home/stm32_lab

CMD ["/bin/bash"]
