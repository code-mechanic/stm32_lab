# ~~~
# Generic project-common CMake module for all STM32 microcontrollers.
#
# Combines MCU target configuration, CMSIS/HAL submodule integration, linker script
# attachment, and post-build binary generation in a single family-agnostic module.
#
# Include from the top-level CMakeLists.txt AFTER project().
#
# Expected input:
#   MCU                 Target part name (e.g. stm32g474re, stm32f407vg, stm32h743zi)
#
# Optional overrides (auto-detected from MCU and third_party/ if omitted):
#   STM32_FAMILY        Series folder prefix (e.g. stm32g4)
#   STM32_SERIES        Short series suffix (e.g. g4)
#   STM32_DEVICE        CMSIS device define (e.g. STM32G474xx)
#   STM32_STARTUP_FILE  Path to GCC startup_*.s file
#   STM32_LINKER_SCRIPT Path to GNU ld linker script
# ~~~

# ---------------------------------------------------------------------------------------
# 1. Enable languages used by the project
# ---------------------------------------------------------------------------------------
# Ensure C, C++, and ASM compilers are active (ASM is required for startup_*.s)
enable_language(CXX C ASM)

# ---------------------------------------------------------------------------------------
# 2. Executable output suffix & IDE tooling
# ---------------------------------------------------------------------------------------
# Emit .elf executables for OpenOCD, GDB, and objcopy conversion
set(CMAKE_EXECUTABLE_SUFFIX ".elf")
# Generate compile_commands.json in the build directory for IDE/clangd code navigation
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ---------------------------------------------------------------------------------------
# 3. Resolve STM32 family, series, and third-party submodule paths from MCU
# ---------------------------------------------------------------------------------------
# Normalize MCU name to lowercase for uniform matching
string(TOLOWER "${MCU}" MCU_LOWER)
string(TOUPPER "${MCU}" MCU_UPPER)

# Parse family ("stm32g4") and short series ("g4") from MCU (e.g. "stm32g474re", "stm32wb55rg")
if(MCU_LOWER MATCHES "^(stm32(wba|wb|wl|mp[0-9]|[a-z][0-9]))")
    if(NOT DEFINED STM32_FAMILY OR "${STM32_FAMILY}" STREQUAL "")
        set(STM32_FAMILY "${CMAKE_MATCH_1}")
    endif()
    if(NOT DEFINED STM32_SERIES OR "${STM32_SERIES}" STREQUAL "")
        set(STM32_SERIES "${CMAKE_MATCH_2}")
    endif()
else()
    message(FATAL_ERROR "Cannot parse STM32 family/series from MCU='${MCU}' (expected stm32<series>..., e.g. stm32g474re)")
endif()

# Locate shared CMSIS Core and family-specific CMSIS Device / HAL submodule roots
set(CMSIS_CORE_DIR "${CMAKE_SOURCE_DIR}/third_party/cmsis_core/CMSIS/Core/Include")
set(CMSIS_DEVICE_DIR "${CMAKE_SOURCE_DIR}/third_party/${STM32_FAMILY}/cmsis_device_${STM32_SERIES}")
set(HAL_DIR "${CMAKE_SOURCE_DIR}/third_party/${STM32_FAMILY}/${STM32_FAMILY}xx_hal_driver")

# Fail early with actionable instructions if required submodules are missing
if(NOT EXISTS "${CMSIS_CORE_DIR}/cmsis_version.h"
   OR NOT EXISTS "${CMSIS_DEVICE_DIR}/Include/${STM32_FAMILY}xx.h"
   OR NOT EXISTS "${HAL_DIR}/Inc/${STM32_FAMILY}xx_hal.h")
    message(FATAL_ERROR
        "CMSIS/HAL submodules for '${STM32_FAMILY}' are missing. Expected:\n"
        "  ${CMSIS_CORE_DIR}\n"
        "  ${CMSIS_DEVICE_DIR}\n"
        "  ${HAL_DIR}\n"
        "Run: git submodule update --init --recursive"
    )
endif()

# Extract root part prefix (e.g. "stm32g474" from "stm32g474re") and flash-size code ("e")
string(SUBSTRING "${MCU_LOWER}" 0 9 MCU_ROOT_LOWER)
string(TOUPPER "${MCU_ROOT_LOWER}" MCU_ROOT_UPPER)
string(LENGTH "${MCU_LOWER}" MCU_LEN)
if(MCU_LEN GREATER_EQUAL 11)
    string(SUBSTRING "${MCU_LOWER}" 10 1 MCU_FLASH_LOWER)
    string(TOUPPER "${MCU_FLASH_LOWER}" MCU_FLASH_UPPER)
else()
    set(MCU_FLASH_LOWER "")
    set(MCU_FLASH_UPPER "")
endif()

# ---------------------------------------------------------------------------------------
# 4. Resolve startup assembly, CMSIS device macro, and linker script
# ---------------------------------------------------------------------------------------
# Auto-detect GCC startup assembly unless explicitly overridden via -DSTM32_STARTUP_FILE=...
if(NOT DEFINED STM32_STARTUP_FILE OR "${STM32_STARTUP_FILE}" STREQUAL "")
    set(_STARTUP_DIR "${CMSIS_DEVICE_DIR}/Source/Templates/gcc")
    if(EXISTS "${_STARTUP_DIR}/startup_${MCU_ROOT_LOWER}xx.s")
        set(STM32_STARTUP_FILE "${_STARTUP_DIR}/startup_${MCU_ROOT_LOWER}xx.s")
    elseif(NOT "${MCU_FLASH_LOWER}" STREQUAL ""
           AND EXISTS "${_STARTUP_DIR}/startup_${MCU_ROOT_LOWER}x${MCU_FLASH_LOWER}.s")
        set(STM32_STARTUP_FILE "${_STARTUP_DIR}/startup_${MCU_ROOT_LOWER}x${MCU_FLASH_LOWER}.s")
    else()
        file(GLOB _STARTUP_CANDIDATES "${_STARTUP_DIR}/startup_${MCU_ROOT_LOWER}*.s")
        list(LENGTH _STARTUP_CANDIDATES _STARTUP_COUNT)
        if(_STARTUP_COUNT GREATER 0)
            list(GET _STARTUP_CANDIDATES 0 STM32_STARTUP_FILE)
        else()
            message(FATAL_ERROR "No GCC startup file matching startup_${MCU_ROOT_LOWER}*.s in ${_STARTUP_DIR}")
        endif()
    endif()
endif()

# Auto-derive CMSIS device macro (e.g. STM32G474xx or STM32G411xB) from startup filename
# unless explicitly overridden via -DSTM32_DEVICE=...
if(NOT DEFINED STM32_DEVICE OR "${STM32_DEVICE}" STREQUAL "")
    get_filename_component(_STARTUP_NAME "${STM32_STARTUP_FILE}" NAME_WE)
    string(REGEX REPLACE "^startup_" "" _DEV_LOWER "${_STARTUP_NAME}")
    if(_DEV_LOWER MATCHES "^(stm32[a-z0-9]+)(x[a-z0-9])$")
        string(TOUPPER "${CMAKE_MATCH_1}" _DEV_HEAD)
        set(_DEV_TAIL "${CMAKE_MATCH_2}")
        if(_DEV_TAIL STREQUAL "xx")
            set(STM32_DEVICE "${_DEV_HEAD}xx")
        else()
            string(SUBSTRING "${_DEV_TAIL}" 1 1 _DEV_SZ)
            string(TOUPPER "${_DEV_SZ}" _DEV_SZ_UP)
            set(STM32_DEVICE "${_DEV_HEAD}x${_DEV_SZ_UP}")
        endif()
    else()
        string(TOUPPER "${_DEV_LOWER}" STM32_DEVICE)
    endif()
endif()

# Auto-detect GNU ld linker script in cmake/linker/ unless explicitly overridden
if(NOT DEFINED STM32_LINKER_SCRIPT OR "${STM32_LINKER_SCRIPT}" STREQUAL "")
    set(_LINKER_DIR "${CMAKE_SOURCE_DIR}/cmake/linker")
    file(GLOB _LINKER_EXACT "${_LINKER_DIR}/${MCU_UPPER}*.ld")
    if(_LINKER_EXACT)
        list(GET _LINKER_EXACT 0 STM32_LINKER_SCRIPT)
    else()
        file(GLOB _LINKER_ROOT "${_LINKER_DIR}/${MCU_ROOT_UPPER}*.ld")
        if(_LINKER_ROOT)
            list(GET _LINKER_ROOT 0 STM32_LINKER_SCRIPT)
        else()
            message(FATAL_ERROR "No linker script found for '${MCU}' in ${_LINKER_DIR}")
        endif()
    endif()
endif()

message(STATUS "STM32 Target: MCU=${MCU}, FAMILY=${STM32_FAMILY}, DEVICE=${STM32_DEVICE}")

# ---------------------------------------------------------------------------------------
# 5. Helper functions
# ---------------------------------------------------------------------------------------
# ~~~
# Attaches CMSIS, startup, SystemInit, and STM32 HAL/LL driver sources to TARGET.
#
# Parameters:
#   TARGET        Executable target name
#   HAL_CONF_DIR  Directory containing stm32<series>xx_hal_conf.h
# ~~~
function(stm32_attach_hal TARGET HAL_CONF_DIR)
    # Create a per-target static HAL library so each app uses its own hal_conf.h
    set(HAL_LIB_TARGET "${TARGET}_${STM32_FAMILY}_hal")

    # Collect all HAL/LL C driver sources and re-glob automatically if submodule files change
    file(GLOB HAL_SOURCES CONFIGURE_DEPENDS
        "${HAL_DIR}/Src/*.c"
    )
    # Exclude ST's *_template.c stubs (apps provide their own MSP/timebase implementations)
    list(FILTER HAL_SOURCES EXCLUDE REGEX ".*_template\\.c$")

    # Build the collected HAL sources as a static library
    add_library(${HAL_LIB_TARGET} STATIC ${HAL_SOURCES})

    # Export app HAL config, HAL headers, CMSIS Device headers, and CMSIS Core headers
    # as PUBLIC so both the HAL library and the linked application target see them
    target_include_directories(${HAL_LIB_TARGET} PUBLIC
        "${HAL_CONF_DIR}"
        "${HAL_DIR}/Inc"
        "${HAL_DIR}/Inc/Legacy"
        "${CMSIS_DEVICE_DIR}/Include"
        "${CMSIS_CORE_DIR}"
    )

    # Propagate USE_HAL_DRIVER and device selection (e.g. STM32G474xx) to HAL and app
    target_compile_definitions(${HAL_LIB_TARGET} PUBLIC
        USE_HAL_DRIVER
        ${STM32_DEVICE}
    )

    # Suppress noisy upstream HAL warnings while keeping strict warnings in application code
    target_compile_options(${HAL_LIB_TARGET} PRIVATE
        -Wno-unused-parameter
        -Wno-sign-compare
    )

    # Link startup and system clock source directly onto the executable so Reset_Handler
    # and the vector table are never pruned and weak IRQ handlers override cleanly
    target_sources(${TARGET} PRIVATE
        "${STM32_STARTUP_FILE}"
        "${CMSIS_DEVICE_DIR}/Source/Templates/system_${STM32_FAMILY}xx.c"
    )

    # Link the compiled HAL library into the application executable
    target_link_libraries(${TARGET} PRIVATE ${HAL_LIB_TARGET})
endfunction()

# ~~~
# Sets the linker script and map file for the given target.
# ~~~
function(TOOLCHAIN_set_linker_script_and_map_file TARGET LINKER_SCRIPT)
    message(STATUS "${TARGET} using linker script: ${LINKER_SCRIPT}")

    # Trigger re-linking whenever the linker script file is modified
    set_target_properties(${TARGET} PROPERTIES LINK_DEPENDS ${LINKER_SCRIPT})

    # Instruct the linker to generate a memory map file alongside the target binary
    target_link_options(${TARGET} PUBLIC
        ${TOOLCHAIN_SET_MAP_PREFIX}${CMAKE_CURRENT_BINARY_DIR}/${TARGET}.map
    )
    # Pass the target's linker script path using the toolchain's script flag prefix
    target_link_options(${TARGET} PUBLIC
        ${TOOLCHAIN_SET_LINKER_SCRIPT_PREFIX}${LINKER_SCRIPT}
    )
endfunction()

# ~~~
# Generates .bin and .hex artifacts and prints firmware section sizes post-build.
# ~~~
function(STM32_add_post_build_targets TARGET)
    # Run objcopy and size automatically after every successful link of TARGET
    add_custom_command(TARGET ${TARGET} POST_BUILD
        # Convert ELF to Intel HEX (for programmers expecting .hex)
        COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${TARGET}> ${CMAKE_CURRENT_BINARY_DIR}/${TARGET}.hex
        # Convert ELF to raw binary (for st-flash / DFU / bootloader flashing)
        COMMAND ${CMAKE_OBJCOPY} -O binary -S $<TARGET_FILE:${TARGET}> ${CMAKE_CURRENT_BINARY_DIR}/${TARGET}.bin
        # Print text/data/bss memory usage summary
        COMMAND ${CMAKE_SIZE} --format=berkeley $<TARGET_FILE:${TARGET}>
        COMMENT "Generating ${TARGET}.hex, ${TARGET}.bin and printing memory usage"
    )
endfunction()

# ~~~
# Configures an STM32 application executable with HAL, startup, linker script,
# and post-build .bin/.hex generation.
#
# Parameters:
#   TARGET        CMake executable target name
#   HAL_CONF_DIR  Directory containing stm32<series>xx_hal_conf.h
# ~~~
function(STM32_configure_application TARGET HAL_CONF_DIR)
    # Attach CMSIS, HAL drivers, startup vector table, and SystemInit
    stm32_attach_hal(${TARGET} ${HAL_CONF_DIR})
    # Attach the resolved MCU linker script and map output
    TOOLCHAIN_set_linker_script_and_map_file(${TARGET} ${STM32_LINKER_SCRIPT})
    # Register post-build .hex/.bin generation and size reporting
    STM32_add_post_build_targets(${TARGET})
endfunction()
