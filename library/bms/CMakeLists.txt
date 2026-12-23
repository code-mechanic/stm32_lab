# Build the freestanding BMS core library as a static archive (no HAL or libc dependency)
add_library(lib_bms STATIC
    Src/bms_core.c  # MCU-agnostic BMS state machine and measurement aggregation
)

# Expose library/bms/Inc publicly so any linking target can include BMS core headers
target_include_directories(lib_bms PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/Inc"
)

# Enforce C99 standard independently of consumer targets
target_compile_features(lib_bms PUBLIC c_std_99)
