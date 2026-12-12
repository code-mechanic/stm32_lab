FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive

# Install core build and developer tools
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    make \
    cmake \
    ninja-build \
    git \
    curl \
    wget \
    ca-certificates \
    python3 \
    python3-pyelftools \
    python3-serial \
    unzip \
    && rm -rf /var/lib/apt/lists/*

# Install ARM Embedded Toolchain & GDB
RUN apt-get update && apt-get install -y --no-install-recommends \
    gcc-arm-none-eabi \
    binutils-arm-none-eabi \
    libnewlib-arm-none-eabi \
    libstdc++-arm-none-eabi-newlib \
    gdb-multiarch \
    && rm -rf /var/lib/apt/lists/*

# Install QEMU for ARM emulation
RUN apt-get update && apt-get install -y --no-install-recommends \
    qemu-system-arm \
    && rm -rf /var/lib/apt/lists/*

# Install hardware flashing & debugging tools (OpenOCD, ST-Link, USB utilities, serial terminals)
RUN apt-get update && apt-get install -y --no-install-recommends \
    openocd \
    stlink-tools \
    usbutils \
    libusb-1.0-0 \
    picocom \
    minicom \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /home/stm32_lab

CMD ["/bin/bash"]
