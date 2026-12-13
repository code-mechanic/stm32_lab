# stm32_lab

Application-focused STM32 development workspace built around STM32 HAL, CMake, Make, and Docker.

## Repository Structure

```text
stm32_lab/
├── application/            # Application projects (HAL-based, board/app logic only)
│   └── hello_world/        # Initial STM32G474RE UART + LED Blink hello world
├── cmake/                  # Toolchain files, MCU modules, HAL integration, linker scripts
│   ├── linker/             # GNU ld linker scripts per MCU
│   ├── stm32.cmake         # Generic STM32 MCU, HAL/CMSIS, linker & post-build CMake module
│   └── toolchain_stm32g474re_arm.cmake
├── docker/                 # Containerized build toolchain (CMake, Ninja, ARM GCC)
├── library/                # Reusable freestanding modules (e.g. library/log)
├── make/                   # Modular Make targets (build.mk in Docker, flash.mk on host)
├── third_party/            # Git submodules (CMSIS core, CMSIS device, HAL drivers)
├── CMakeLists.txt          # Top-level CMake entry point
└── Makefile                # Top-level Make entry point
```

## Setup Submodules

```bash
git submodule update --init --recursive
```

## Quick Start (Build in Docker, Flash/Serial on Host)

```bash
# 1. Build and start the build container
make docker_build
make docker_start

# 2. Build Hello World inside Docker
make build

# 3. Flash, reset, or open serial monitor on the host machine
make stflash    # or: make flash
make serial     # 115200 8N1 on /dev/ttyACM0
```

Host tools required for flashing/serial (`make/flash.mk`):

```bash
sudo apt install stlink-tools openocd picocom
```

Override defaults when adding new applications or MCUs:

```bash
make build APP=hello_world MCU=stm32g474re BUILD_TYPE=Release
```
