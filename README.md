# stm32_lab

Application-focused STM32 development workspace built around STM32 HAL, CMake, Make, and Docker.

## Repository Structure

```text
stm32_lab/
├── application/            # Application projects (HAL-based, board/app logic only)
│   └── hello_world/        # Initial STM32G474RE UART + LED Blink hello world
├── cmake/                  # Toolchain files, MCU modules, HAL integration, linker scripts
│   ├── linker/             # GNU ld linker scripts per MCU
│   ├── stm32g4_hal.cmake   # STM32G4 HAL & CMSIS CMake library helper
│   ├── stm32g474re.cmake   # STM32G474RE MCU configuration & helpers
│   └── toolchain_stm32g474re_arm.cmake
├── docker/                 # Containerized toolchain, OpenOCD, st-link, QEMU environment
├── make/                   # Modular Make targets (build.mk, flash.mk)
├── third_party/            # Git submodules (CMSIS core, CMSIS device, HAL drivers)
├── CMakeLists.txt          # Top-level CMake entry point
└── Makefile                # Top-level Make entry point
```

## Setup Submodules

```bash
git submodule update --init --recursive
```

## Quick Start (Docker Workflow)

```bash
# 1. Build and start the container
make docker_build
make docker_start

# 2. Build Hello World for STM32G474RE
make build

# 3. Flash and open serial monitor (115200 8N1)
make flash
make serial
```

Override defaults when adding new applications or MCUs:

```bash
make build APP=hello_world MCU=stm32g474re BUILD_TYPE=Release
```
