# STM32 Lab Docker Environment

This directory contains the Docker setup for STM32 Lab development, building, QEMU emulation, and hardware flashing/debugging.

## Included Tools
- **Base OS:** `ubuntu:24.04`
- **ARM Toolchain:** `gcc-arm-none-eabi`, `binutils-arm-none-eabi`, `libnewlib-arm-none-eabi`, `libstdc++-arm-none-eabi-newlib`
- **Debugger:** `gdb-multiarch`
- **Emulator:** `qemu-system-arm`
- **Hardware Flashing & Debugging:** `openocd`, `stlink-tools`, `picocom`, `minicom`
- **Build Tools:** `make`, `cmake`, `ninja-build`, `python3` (`pyelftools`, `pyserial`)

## Quick Start

### 1. Build Docker image locally
```bash
make docker_build
```

### 2. Start container (with USB passthrough & GDB ports)
```bash
make docker_start
```

### 3. Build / Flash via Make (runs inside the container automatically)
```bash
make build
make flash
make serial
```

### 4. Open shell in container
```bash
make docker_shell
```

### 5. Stop container
```bash
make docker_stop
```

## Hardware USB Access
The container mounts `/dev/bus/usb` and runs in privileged mode to allow `st-flash`, `openocd`, or serial terminals (`picocom /dev/ttyACM0`) to communicate directly with physical STM32 boards (e.g., NUCLEO-G474RE).

## Debugging Ports
- Port `1234`: QEMU GDB Server
- Port `3333`: OpenOCD GDB Server
- Port `4444`: OpenOCD Telnet
