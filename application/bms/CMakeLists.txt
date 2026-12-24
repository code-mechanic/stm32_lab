# Define the 12V BMS firmware executable target
add_executable(bms
    Src/main.c               # Entry point, clock setup, UART/LED init, periodic BMS loop
    Src/afe_mock.c           # Mock 4S LiFePO4 AFE backend for pre-hardware bring-up
    Src/bsp_i2c.c            # STM32G474RE I2C1 BSP driver with timeout & bus recovery
    Src/bsp_adc.c            # STM32G474RE calibrated 12-bit ADC1 BSP driver
    Src/bsp_gpio.c           # Protection FET outputs (fail-safe OFF) & ALERT EXTI
    Src/stm32g4xx_hal_msp.c  # HAL MCU Support Package callbacks
    Src/stm32g4xx_it.c       # Cortex-M4 fault handlers, SysTick, and ALERT EXTI ISR
)

# Expose application headers (main.h, bms_config.h, bsp_*.h, stm32g4xx_*.h)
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
