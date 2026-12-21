# Define the firmware executable target from the classic_ciphers application C source files
add_executable(classic_ciphers
    Src/main.c               # Application entry point, clock setup, UART RX frame loop, decrypt/print
    Src/stm32g4xx_hal_msp.c  # HAL MCU Support Package callbacks (clock/pin muxing for peripherals)
    Src/stm32g4xx_it.c       # Cortex-M4 fault handlers and SysTick ISR calling HAL_IncTick()
)

# Expose the application's Inc/ directory (main.h, stm32g4xx_it.h, stm32g4xx_hal_conf.h)
target_include_directories(classic_ciphers PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Inc"
)

# Link the freestanding logging and classical cryptography libraries
target_link_libraries(classic_ciphers PRIVATE
    lib_log
    lib_crypto
)

# Attach STM32G4 HAL, CMSIS, startup assembly, linker script, and .hex/.bin post-build steps
STM32_configure_application(classic_ciphers "${CMAKE_CURRENT_SOURCE_DIR}/Inc")
