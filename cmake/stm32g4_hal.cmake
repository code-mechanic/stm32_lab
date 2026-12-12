# ~~~
# STM32G4 HAL & CMSIS integration module.
# Uses the git submodules in third_party/cmsis_core and third_party/stm32g4/.
# ~~~

set(CMSIS_CORE_DIR "${CMAKE_SOURCE_DIR}/third_party/cmsis_core/CMSIS/Core/Include")
set(CMSIS_DEVICE_G4_DIR "${CMAKE_SOURCE_DIR}/third_party/stm32g4/cmsis_device_g4")
set(HAL_G4_DIR "${CMAKE_SOURCE_DIR}/third_party/stm32g4/stm32g4xx_hal_driver")

if(NOT EXISTS "${CMSIS_CORE_DIR}/core_cm4.h"
   OR NOT EXISTS "${CMSIS_DEVICE_G4_DIR}/Include/stm32g4xx.h"
   OR NOT EXISTS "${HAL_G4_DIR}/Inc/stm32g4xx_hal.h")
    message(FATAL_ERROR
        "STM32G4 HAL/CMSIS submodules are missing. Run:\n"
        "  git submodule update --init --recursive"
    )
endif()

# ~~~
# Attaches CMSIS, startup, SystemInit, and STM32G4xx HAL driver sources to TARGET.
#
# Parameters:
#   TARGET        Executable target name
#   HAL_CONF_DIR  Directory containing stm32g4xx_hal_conf.h
#   DEVICE_DEF    Device preprocessor define (e.g. STM32G474xx)
#   STARTUP_ASM   Path to GCC startup_*.s file
# ~~~
function(stm32g4_attach_hal TARGET HAL_CONF_DIR DEVICE_DEF STARTUP_ASM)
    set(HAL_LIB_TARGET "${TARGET}_stm32g4_hal")

    file(GLOB HAL_SOURCES CONFIGURE_DEPENDS
        "${HAL_G4_DIR}/Src/*.c"
    )
    list(FILTER HAL_SOURCES EXCLUDE REGEX ".*_template\\.c$")

    add_library(${HAL_LIB_TARGET} STATIC ${HAL_SOURCES})

    target_include_directories(${HAL_LIB_TARGET} PUBLIC
        "${HAL_CONF_DIR}"
        "${HAL_G4_DIR}/Inc"
        "${HAL_G4_DIR}/Inc/Legacy"
        "${CMSIS_DEVICE_G4_DIR}/Include"
        "${CMSIS_CORE_DIR}"
    )

    target_compile_definitions(${HAL_LIB_TARGET} PUBLIC
        USE_HAL_DRIVER
        ${DEVICE_DEF}
    )

    # Suppress noisy upstream HAL warnings while keeping strict warnings in application code
    target_compile_options(${HAL_LIB_TARGET} PRIVATE
        -Wno-unused-parameter
        -Wno-sign-compare
    )

    # Link startup and system clock source directly onto the executable so Reset_Handler
    # and the vector table are never pruned and weak IRQ handlers override cleanly.
    target_sources(${TARGET} PRIVATE
        "${STARTUP_ASM}"
        "${CMSIS_DEVICE_G4_DIR}/Source/Templates/system_stm32g4xx.c"
    )

    target_link_libraries(${TARGET} PRIVATE ${HAL_LIB_TARGET})
endfunction()
