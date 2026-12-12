# Define the firmware executable target from the application's C source files
add_executable(hello_world
    Src/main.c               # Application entry point, clock setup, GPIO/UART init, main loop
    Src/stm32g4xx_hal_msp.c  # HAL MCU Support Package callbacks (clock/pin muxing for peripherals)
    Src/stm32g4xx_it.c       # Cortex-M4 fault handlers and SysTick ISR calling HAL_IncTick()
    Src/syscalls.c           # Newlib syscall stubs redirecting printf/stdout/stderr to UART
)

# Expose the application's Inc/ directory (main.h, stm32g4xx_it.h, stm32g4xx_hal_conf.h)
target_include_directories(hello_world PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Inc"
)

# Attach STM32G4 HAL, CMSIS, startup assembly, linker script, and .hex/.bin post-build steps
STM32_configure_application(hello_world "${CMAKE_CURRENT_SOURCE_DIR}/Inc")
