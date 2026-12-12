# ~~~
# CMake toolchain file for cross-compiling STM32G474RE firmware with GNU ARM (arm-none-eabi-gcc).
#
# Usage:
#   cmake -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain_stm32g474re_arm.cmake [-DTOOLCHAIN_PATH=/usr] ..
# ~~~

# ---------------------------------------------------------------------------------------
# 1. Target system definition
# ---------------------------------------------------------------------------------------
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

# ---------------------------------------------------------------------------------------
# 2. Skip compiler sanity checks
# ---------------------------------------------------------------------------------------
set(CMAKE_C_COMPILER_WORKS 1)
set(CMAKE_CXX_COMPILER_WORKS 1)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# ---------------------------------------------------------------------------------------
# 3. Toolchain location
# ---------------------------------------------------------------------------------------
if(NOT DEFINED TOOLCHAIN_PATH OR "${TOOLCHAIN_PATH}" STREQUAL "")
    set(TOOLCHAIN_PATH "/usr")
endif()

set(TOOLCHAIN_BIN_DIR ${TOOLCHAIN_PATH}/bin)

if(CMAKE_HOST_WIN32)
    set(TOOLCHAIN_EXT ".exe")
elseif(CMAKE_HOST_UNIX)
    set(TOOLCHAIN_EXT "")
else()
    message(FATAL_ERROR "Neither Windows or Unix host system detected")
endif()

# ---------------------------------------------------------------------------------------
# 4. Find-command sysroot isolation
# ---------------------------------------------------------------------------------------
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

# ---------------------------------------------------------------------------------------
# 5. Compiler / assembler / linker / archiver / binutils executables
# ---------------------------------------------------------------------------------------
set(CMAKE_C_COMPILER
    ${TOOLCHAIN_BIN_DIR}/arm-none-eabi-gcc${TOOLCHAIN_EXT}
    CACHE INTERNAL "C Compiler")
set(CMAKE_CXX_COMPILER
    ${TOOLCHAIN_BIN_DIR}/arm-none-eabi-g++${TOOLCHAIN_EXT}
    CACHE INTERNAL "C++ Compiler")
set(CMAKE_ASM_COMPILER
    ${TOOLCHAIN_BIN_DIR}/arm-none-eabi-gcc${TOOLCHAIN_EXT}
    CACHE INTERNAL "ASM Compiler")
set(CMAKE_LINKER
    ${TOOLCHAIN_BIN_DIR}/arm-none-eabi-gcc${TOOLCHAIN_EXT}
    CACHE INTERNAL "Linker")
set(CMAKE_AR
    ${TOOLCHAIN_BIN_DIR}/arm-none-eabi-ar${TOOLCHAIN_EXT}
    CACHE INTERNAL "Archiver")
set(CMAKE_OBJCOPY
    ${TOOLCHAIN_BIN_DIR}/arm-none-eabi-objcopy${TOOLCHAIN_EXT}
    CACHE INTERNAL "Objcopy")
set(CMAKE_OBJDUMP
    ${TOOLCHAIN_BIN_DIR}/arm-none-eabi-objdump${TOOLCHAIN_EXT}
    CACHE INTERNAL "Objdump")
set(CMAKE_SIZE
    ${TOOLCHAIN_BIN_DIR}/arm-none-eabi-size${TOOLCHAIN_EXT}
    CACHE INTERNAL "Size")

# ---------------------------------------------------------------------------------------
# 6. Common compiler/assembler flags (STM32G474RE: Cortex-M4F, FPv4-SP-D16, hard ABI)
# ---------------------------------------------------------------------------------------
set(MCU_FLAGS "-mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard")

set(CMAKE_C_FLAGS
    "${MCU_FLAGS} -ffunction-sections -fdata-sections -Wall -Wextra"
    CACHE INTERNAL "C Compiler options")
set(CMAKE_CXX_FLAGS
    "${MCU_FLAGS} -ffunction-sections -fdata-sections -Wall -Wextra -fno-exceptions -fno-rtti"
    CACHE INTERNAL "C++ Compiler options")
set(CMAKE_ASM_FLAGS
    "${MCU_FLAGS} -x assembler-with-cpp"
    CACHE INTERNAL "ASM Compiler options")

# ---------------------------------------------------------------------------------------
# 7. Linker flags
# ---------------------------------------------------------------------------------------
set(CMAKE_EXE_LINKER_FLAGS
    "${MCU_FLAGS} -Wl,--gc-sections -specs=nano.specs -specs=nosys.specs"
    CACHE INTERNAL "Linker options")

# ---------------------------------------------------------------------------------------
# 8. Debug / Release build-type flags
# ---------------------------------------------------------------------------------------
# Debug build options
set(CMAKE_C_FLAGS_DEBUG
    "-DDEBUG -Og -g3"
    CACHE INTERNAL "C Compiler options for debug build type")
set(CMAKE_CXX_FLAGS_DEBUG
    "${CMAKE_C_FLAGS_DEBUG}"
    CACHE INTERNAL "C++ Compiler options for debug build type")
set(CMAKE_ASM_FLAGS_DEBUG
    "-DDEBUG -g3"
    CACHE INTERNAL "ASM Compiler options for debug build type")
set(CMAKE_EXE_LINKER_FLAGS_DEBUG
    ""
    CACHE INTERNAL "Linker options for debug build type")

# Release build options
set(CMAKE_C_FLAGS_RELEASE
    "-Os"
    CACHE INTERNAL "C Compiler options for release build type")
set(CMAKE_CXX_FLAGS_RELEASE
    "${CMAKE_C_FLAGS_RELEASE}"
    CACHE INTERNAL "C++ Compiler options for release build type")
set(CMAKE_ASM_FLAGS_RELEASE
    ""
    CACHE INTERNAL "ASM Compiler options for release build type")
set(CMAKE_EXE_LINKER_FLAGS_RELEASE
    ""
    CACHE INTERNAL "Linker options for release build type")

# ---------------------------------------------------------------------------------------
# 9. Output format helpers
# ---------------------------------------------------------------------------------------
set(TOOLCHAIN_SET_MAP_PREFIX
    "-Wl,-Map="
    CACHE INTERNAL "Prefix to set map file for the executable")
set(TOOLCHAIN_SET_LINKER_SCRIPT_PREFIX
    "-T"
    CACHE INTERNAL "Prefix to set linker script for the executable")
set(TOOLCHAIN_LINKER_SCRIPT_EXT
    "ld"
    CACHE INTERNAL "Linker script file extension")
