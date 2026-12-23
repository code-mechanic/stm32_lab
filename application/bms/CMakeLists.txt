# Define the 12V BMS firmware executable target
add_executable(bms
    Src/main.c               # Entry point, clock setup, UART/LED init, periodic BMS loop
    Src/afe_mock.c           # Mock 4S LiFePO4 AFE backend for pre-hardware bring-up
    Src/stm32g4xx_hal_msp.c  # HAL MCU Support Package callbacks
    Src/stm32g4xx_it.c       # Cortex-M4 fault handlers and SysTick ISR
)

# Expose application headers (main.h, bms_config.h, stm32g4xx_hal_conf.h, stm32g4xx_it.h)
target_include_directories(bms PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Inc"
)

# Link freestanding custom logging and BMS core libraries
target_link_libraries(bms PRIVATE
    lib_log
    lib_bms
)

# Attach STM32G4 HAL, CMSIS, startup assembly, linker script, and .hex/.bin post-build steps
STM32_configure_application(bms "${CMAKE_CURRENT_SOURCE_DIR}/Inc")
