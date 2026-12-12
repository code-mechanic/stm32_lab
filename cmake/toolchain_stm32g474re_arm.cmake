# ~~~
# CMake toolchain file for cross-compiling STM32G474RE firmware with GNU ARM (arm-none-eabi-gcc).
#
# Usage:
#   cmake -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain_stm32g474re_arm.cmake [-DTOOLCHAIN_PATH=/usr] ..
# ~~~

# ---------------------------------------------------------------------------------------
# 1. Target system definition
# ---------------------------------------------------------------------------------------
# Tell CMake we are cross-compiling for bare-metal/RTOS without a host OS
set(CMAKE_SYSTEM_NAME Generic)
# Identify target CPU architecture for CMake metadata
set(CMAKE_SYSTEM_PROCESSOR arm)

# ---------------------------------------------------------------------------------------
# 2. Skip compiler sanity checks
# ---------------------------------------------------------------------------------------
# Bypass CMake's default executable link test because linker scripts and startup code are
# attached per-target later, not at toolchain probe time
set(CMAKE_C_COMPILER_WORKS 1)
set(CMAKE_CXX_COMPILER_WORKS 1)
# Force any internal try_compile() checks to build static libraries instead of linking
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# ---------------------------------------------------------------------------------------
# 3. Toolchain location
# ---------------------------------------------------------------------------------------
# Default TOOLCHAIN_PATH to /usr (Ubuntu apt install root) if not passed via -DTOOLCHAIN_PATH
if(NOT DEFINED TOOLCHAIN_PATH OR "${TOOLCHAIN_PATH}" STREQUAL "")
    set(TOOLCHAIN_PATH "/usr")
endif()

# Derive the directory containing compiler/binutils binaries
set(TOOLCHAIN_BIN_DIR ${TOOLCHAIN_PATH}/bin)

# Append .exe on Windows hosts or leave empty on Unix/Linux/macOS hosts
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
# Allow find_program() to locate host build tools (e.g. ninja, python) on the host
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
# Restrict library, header, and package lookups strictly to target sysroot/find roots
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

# ---------------------------------------------------------------------------------------
# 5. Compiler / assembler / linker / archiver / binutils executables
# ---------------------------------------------------------------------------------------
# Point C, C++, ASM compilers and the linker driver to the GNU ARM embedded binaries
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
# Point archiver and ELF inspection/conversion tools used by post-build commands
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
# Select Cortex-M4 core, Thumb-2 instruction set, single-precision FPU, and hard-float ABI
set(MCU_FLAGS "-mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard")

# Place each function/data item in its own section so --gc-sections can prune unused code,
# and enable standard compiler warnings
set(CMAKE_C_FLAGS
    "${MCU_FLAGS} -ffunction-sections -fdata-sections -Wall -Wextra"
    CACHE INTERNAL "C Compiler options")
# Disable C++ exceptions and RTTI to minimize flash/RAM footprint on embedded targets
set(CMAKE_CXX_FLAGS
    "${MCU_FLAGS} -ffunction-sections -fdata-sections -Wall -Wextra -fno-exceptions -fno-rtti"
    CACHE INTERNAL "C++ Compiler options")
# Pass assembly files through the C preprocessor so #define/#include work in .s files
set(CMAKE_ASM_FLAGS
    "${MCU_FLAGS} -x assembler-with-cpp"
    CACHE INTERNAL "ASM Compiler options")

# ---------------------------------------------------------------------------------------
# 7. Linker flags
# ---------------------------------------------------------------------------------------
# Enable garbage collection of unused sections and link compact newlib-nano + nosys stubs
set(CMAKE_EXE_LINKER_FLAGS
    "${MCU_FLAGS} -Wl,--gc-sections -specs=nano.specs -specs=nosys.specs"
    CACHE INTERNAL "Linker options")

# ---------------------------------------------------------------------------------------
# 8. Debug / Release build-type flags
# ---------------------------------------------------------------------------------------
# Debug build: define DEBUG, optimize minimally for debugging (-Og), emit full DWARF3 info (-g3)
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

# Release build: optimize for minimal flash size (-Os)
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
# Toolchain-agnostic prefixes consumed by MCU helper functions to emit .map files and pass .ld scripts
set(TOOLCHAIN_SET_MAP_PREFIX
    "-Wl,-Map="
    CACHE INTERNAL "Prefix to set map file for the executable")
set(TOOLCHAIN_SET_LINKER_SCRIPT_PREFIX
    "-T"
    CACHE INTERNAL "Prefix to set linker script for the executable")
set(TOOLCHAIN_LINKER_SCRIPT_EXT
    "ld"
    CACHE INTERNAL "Linker script file extension")
