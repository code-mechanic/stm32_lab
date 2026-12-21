# Path to STMicroelectronics STCryptoLib middleware submodule
set(STCRYPTOLIB_DIR "${CMAKE_SOURCE_DIR}/third_party/stm32_mw_stcryptolib")
set(STCRYPTOLIB_LIB "${STCRYPTOLIB_DIR}/lib/libSTM32Cryptographic_CM4.a")

if(NOT EXISTS "${STCRYPTOLIB_LIB}")
    message(FATAL_ERROR
        "STCryptoLib submodule not found at ${STCRYPTOLIB_LIB}\n"
        "Run: git submodule update --init --recursive"
    )
endif()

# Define the firmware executable target from the aes-cbc application C source files
add_executable(aes-cbc
    Src/main.c               # Application entry point, clock setup, NIST SP 800-38A F.2.1 AES-128-CBC test
    Src/stm32g4xx_hal_msp.c  # HAL MCU Support Package callbacks (clock/pin muxing for peripherals)
    Src/stm32g4xx_it.c       # Cortex-M4 fault handlers and SysTick ISR calling HAL_IncTick()
)

# Expose the application's Inc/ directory and STCryptoLib headers
target_include_directories(aes-cbc PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Inc"
    "${STCRYPTOLIB_DIR}/include"
    "${STCRYPTOLIB_DIR}/include/cipher"
)

# Link the freestanding logging library and STCryptoLib Cortex-M4 archive
target_link_libraries(aes-cbc PRIVATE
    lib_log
    "${STCRYPTOLIB_LIB}"
)

# Attach STM32G4 HAL, CMSIS, startup assembly, linker script, and .hex/.bin post-build steps
STM32_configure_application(aes-cbc "${CMAKE_CURRENT_SOURCE_DIR}/Inc")
