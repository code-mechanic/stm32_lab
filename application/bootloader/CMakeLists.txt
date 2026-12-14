# Define the firmware executable target from the bootloader C source files
add_executable(bootloader
    Src/main.c  # Bootloader entry point
)

# Expose the application's Inc/ directory (stm32g4xx_hal_conf.h, etc.)
target_include_directories(bootloader PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Inc"
)

# Attach STM32G4 HAL, CMSIS, startup assembly, linker script, and .hex/.bin post-build steps
STM32_configure_application(bootloader "${CMAKE_CURRENT_SOURCE_DIR}/Inc")
