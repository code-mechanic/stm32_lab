# ~~~
# Project-common CMake module for STM32G474RE targets.
#
# Include from the top-level CMakeLists.txt AFTER project().
# ~~~

# ---------------------------------------------------------------------------------------
# 1. Enable languages used by the project
# ---------------------------------------------------------------------------------------
enable_language(CXX C ASM)

# ---------------------------------------------------------------------------------------
# 2. Executable output suffix & IDE tooling
# ---------------------------------------------------------------------------------------
set(CMAKE_EXECUTABLE_SUFFIX ".elf")
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ---------------------------------------------------------------------------------------
# 3. MCU / Device configuration
# ---------------------------------------------------------------------------------------
set(STM32_FAMILY "stm32g4")
set(STM32_DEVICE "STM32G474xx")
set(STM32_LINKER_SCRIPT "${CMAKE_SOURCE_DIR}/cmake/linker/STM32G474RETx_FLASH.ld")
set(STM32_STARTUP_FILE
    "${CMAKE_SOURCE_DIR}/third_party/stm32g4/cmsis_device_g4/Source/Templates/gcc/startup_stm32g474xx.s"
)

include(${CMAKE_CURRENT_LIST_DIR}/stm32g4_hal.cmake)

# ---------------------------------------------------------------------------------------
# 4. Helper functions
# ---------------------------------------------------------------------------------------
# ~~~
# Sets the linker script and map file for the given target.
# ~~~
function(TOOLCHAIN_set_linker_script_and_map_file TARGET LINKER_SCRIPT)
    message(STATUS "${TARGET} using linker script: ${LINKER_SCRIPT}")

    set_target_properties(${TARGET} PROPERTIES LINK_DEPENDS ${LINKER_SCRIPT})

    target_link_options(${TARGET} PUBLIC
        ${TOOLCHAIN_SET_MAP_PREFIX}${CMAKE_CURRENT_BINARY_DIR}/${TARGET}.map
    )
    target_link_options(${TARGET} PUBLIC
        ${TOOLCHAIN_SET_LINKER_SCRIPT_PREFIX}${LINKER_SCRIPT}
    )
endfunction()

# ~~~
# Generates .bin and .hex artifacts and prints firmware section sizes post-build.
# ~~~
function(STM32_add_post_build_targets TARGET)
    add_custom_command(TARGET ${TARGET} POST_BUILD
        COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${TARGET}> ${CMAKE_CURRENT_BINARY_DIR}/${TARGET}.hex
        COMMAND ${CMAKE_OBJCOPY} -O binary -S $<TARGET_FILE:${TARGET}> ${CMAKE_CURRENT_BINARY_DIR}/${TARGET}.bin
        COMMAND ${CMAKE_SIZE} --format=berkeley $<TARGET_FILE:${TARGET}>
        COMMENT "Generating ${TARGET}.hex, ${TARGET}.bin and printing memory usage"
    )
endfunction()

# ~~~
# Configures an STM32G474RE application executable with HAL, startup, linker script,
# and post-build .bin/.hex generation.
#
# Parameters:
#   TARGET        CMake executable target name
#   HAL_CONF_DIR  Directory containing stm32g4xx_hal_conf.h
# ~~~
function(STM32_configure_application TARGET HAL_CONF_DIR)
    stm32g4_attach_hal(${TARGET} ${HAL_CONF_DIR} ${STM32_DEVICE} ${STM32_STARTUP_FILE})
    TOOLCHAIN_set_linker_script_and_map_file(${TARGET} ${STM32_LINKER_SCRIPT})
    STM32_add_post_build_targets(${TARGET})
endfunction()
