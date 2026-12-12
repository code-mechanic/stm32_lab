add_executable(hello_world
    Src/main.c
    Src/stm32g4xx_hal_msp.c
    Src/stm32g4xx_it.c
    Src/syscalls.c
)

target_include_directories(hello_world PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Inc"
)

STM32_configure_application(hello_world "${CMAKE_CURRENT_SOURCE_DIR}/Inc")
