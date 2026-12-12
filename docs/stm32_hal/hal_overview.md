# STM32 HAL & Low-Layer (LL) Overview

STM32 Lab uses STMicroelectronics' **modular STM32Cube software component** repositories as Git submodules under `third_party/`, rather than cloning a full monolithic `STM32CubeXX` package. This keeps the workspace lightweight and makes it straightforward to add new STM32 families (F4, H7, etc.) alongside STM32G4 while sharing the common ARM CMSIS Core layer.

## Architecture & Layering

```text
+-------------------------------------------------------------------+
|  Application Layer (application/<app>/)                           |
|  main.c, stm32g4xx_hal_msp.c, stm32g4xx_it.c, stm32g4xx_hal_conf.h|
+-------------------------------------------------------------------+
|  HAL / LL Driver Layer                                            |
|  third_party/stm32g4/stm32g4xx_hal_driver                         |
|    - HAL: high-level portable APIs (stm32g4xx_hal_*.c/.h)         |
|    - LL : fast register-level inline APIs (stm32g4xx_ll_*.c/.h)   |
+-------------------------------------------------------------------+
|  CMSIS Device Layer (MCU registers, IRQ vectors, startup)         |
|  third_party/stm32g4/cmsis_device_g4                              |
+-------------------------------------------------------------------+
|  CMSIS Core Layer (ARM Cortex-M core, NVIC, SysTick, MPU, FPU)    |
|  third_party/cmsis_core                                           |
+-------------------------------------------------------------------+
```

> **Interactive HTML Diagram:** Open [file_inclusion_model.html](file_inclusion_model.html) in a browser for an interactive diagram covering **HAL**, **LL Standalone**, and **Mixed HAL + LL** inclusion flows across all four architecture layers.

> **Startup note:** `startup_stm32g474xx.s` (CMSIS Device layer) defines `g_pfnVectors` and `Reset_Handler`, which calls `SystemInit()` in `system_stm32g4xx.c`, initializes `.data`/`.bss`, runs `__libc_init_array`, and branches to `main()`. Both HAL and LL applications rely on this same CMSIS Device + CMSIS Core foundation.

## Third-Party Repositories

| Component             | Submodule Path                             | Upstream Repository                                            |
| --------------------- | ------------------------------------------ | -------------------------------------------------------------- |
| CMSIS Core            | `third_party/cmsis_core`                   | https://github.com/STMicroelectronics/cmsis-core.git           |
| CMSIS Device (G4)     | `third_party/stm32g4/cmsis_device_g4`      | https://github.com/STMicroelectronics/cmsis-device-g4.git      |
| STM32G4 HAL/LL Driver | `third_party/stm32g4/stm32g4xx_hal_driver` | https://github.com/STMicroelectronics/stm32g4xx-hal-driver.git |

### 1. `cmsis-core` (`third_party/cmsis_core`)

- **Role:** Standardized ARM Cortex processor core interface (ST's mirror/subset of ARM's `CMSIS_6`).
- **Provides:** Core peripheral definitions (`core_cm4.h` for NVIC, SysTick, SCB, FPU, MPU), compiler-agnostic intrinsics (`cmsis_compiler.h`, `cmsis_gcc.h`), and version macros (`cmsis_version.h`). Shared across all STM32 families.

### 2. `cmsis-device-g4` (`third_party/stm32g4/cmsis_device_g4`)

- **Role:** STM32G4-series silicon support bridging ARM's Cortex-M4 core and STM32G4 peripherals.
- **Provides:** Family umbrella header (`stm32g4xx.h`), device register maps and `IRQn_Type` (`stm32g474xx.h`, etc.), GCC startup assembly (`startup_stm32g474xx.s`), and `SystemInit()` / `SystemCoreClock` (`system_stm32g4xx.c/.h`).

### 3. `stm32g4xx-hal-driver` (`third_party/stm32g4/stm32g4xx_hal_driver`)

- **Role:** STMicroelectronics' dual-layer peripheral driver package containing both **HAL** and **LL** drivers.

## CMake Integration in `stm32_lab`

In this repository, [cmake/stm32.cmake](../../cmake/stm32.cmake) wires all three submodules together generically for any STM32 family via `stm32_attach_hal()` and `STM32_configure_application()`:

1. Compiles the HAL/LL driver sources (`third_party/stm32g4/stm32g4xx_hal_driver/Src/*.c`, excluding `*_template.c`) into a static library configured by the application's own `stm32g4xx_hal_conf.h` (LL `.c` files compile cleanly as empty translation units unless `-DUSE_FULL_LL_DRIVER` is defined).
2. Exposes include paths from `cmsis_core`, `cmsis_device_g4`, `stm32g4xx_hal_driver`, and the application's `Inc/` folder, along with `-DUSE_HAL_DRIVER` and `-DSTM32G474xx`.
3. Attaches `startup_stm32g474xx.s` and `system_stm32g4xx.c` directly to the application executable target so the vector table is preserved and weak IRQ handlers in startup assembly are overridden by `stm32g4xx_it.c`.
