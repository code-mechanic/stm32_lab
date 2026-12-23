# Enforce minimum CMake version supporting modern target properties and presets
cmake_minimum_required(VERSION 3.20)

# Select target STM32 MCU part name (used by cmake/stm32.cmake) and application folder (application/<APP>/);
# both can be overridden from the command line via -DMCU=... and -DAPP=...
set(MCU "stm32g474re" CACHE STRING "Target STM32 part name (e.g. stm32g474re, stm32f407vg)")
set(APP "hello_world" CACHE STRING "Application directory name under application/<app>")

# Declare the project name (sanitize nested APP paths like cryptography/aes-cbc)
# and enable C, C++, and Assembly toolchains
string(REPLACE "/" "_" APP_PROJECT_NAME "${APP}")
project(stm32_lab_${APP_PROJECT_NAME} LANGUAGES C CXX ASM)

# Enforce C99 and C++17 language standards without silent fallback
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Validate and load the generic STM32 CMake module (resolves HAL, CMSIS, startup, and linker helpers)
set(STM32_CMAKE_FILE "${CMAKE_CURRENT_SOURCE_DIR}/cmake/stm32.cmake")
if(NOT EXISTS "${STM32_CMAKE_FILE}")
    message(FATAL_ERROR "Missing generic STM32 module: ${STM32_CMAKE_FILE}")
endif()
include("${STM32_CMAKE_FILE}")

# Validate and build shared project libraries under library/
set(LIB_LOG_DIR "${CMAKE_CURRENT_SOURCE_DIR}/library/log")
if(NOT EXISTS "${LIB_LOG_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "Shared log library module not found at ${LIB_LOG_DIR}/CMakeLists.txt")
endif()
add_subdirectory("${LIB_LOG_DIR}")

set(LIB_CRYPTO_DIR "${CMAKE_CURRENT_SOURCE_DIR}/library/crypto")
if(NOT EXISTS "${LIB_CRYPTO_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "Shared crypto library module not found at ${LIB_CRYPTO_DIR}/CMakeLists.txt")
endif()
add_subdirectory("${LIB_CRYPTO_DIR}")

set(LIB_BMS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/library/bms")
if(NOT EXISTS "${LIB_BMS_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "Shared BMS library module not found at ${LIB_BMS_DIR}/CMakeLists.txt")
endif()
add_subdirectory("${LIB_BMS_DIR}")

# Validate that the selected application provides a CMakeLists.txt entry point
set(APP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/application/${APP}")
if(NOT EXISTS "${APP_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "Application '${APP}' not found at ${APP_DIR}/CMakeLists.txt")
endif()

# Recurse into the selected application directory to define and configure its firmware target
add_subdirectory("${APP_DIR}")
