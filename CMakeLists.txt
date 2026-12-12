cmake_minimum_required(VERSION 3.20)

# Target MCU and application selection (override with -DMCU=... -DAPP=...)
set(MCU "stm32g474re" CACHE STRING "Target STM32 MCU module name in cmake/<mcu>.cmake")
set(APP "hello_world" CACHE STRING "Application directory name under application/<app>")

project(stm32_lab_${APP} LANGUAGES C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(MCU_CMAKE_FILE "${CMAKE_CURRENT_SOURCE_DIR}/cmake/${MCU}.cmake")
if(NOT EXISTS "${MCU_CMAKE_FILE}")
    message(FATAL_ERROR "Unsupported MCU '${MCU}': ${MCU_CMAKE_FILE} not found")
endif()
include("${MCU_CMAKE_FILE}")

set(APP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/application/${APP}")
if(NOT EXISTS "${APP_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "Application '${APP}' not found at ${APP_DIR}/CMakeLists.txt")
endif()

add_subdirectory("${APP_DIR}")
