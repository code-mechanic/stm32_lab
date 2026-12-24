# Build the freestanding BMS core library as a static archive (no HAL or libc dependency)
add_library(lib_bms STATIC
    Src/bms_protect.c  # Pack protection state machine (OV/UV/OC/SC/OT/UT/Open-Wire)
    Src/bms_balance.c  # BQ76925-safe non-adjacent passive cell balancing
    Src/bms_soc.c      # Fixed-point LiFePO4 OCV lookup and Coulomb counting
    Src/bms_ntc.c      # Fixed-point 103AT-11 NTC lookup table converter
    Src/bms_crc.c      # CRC-8 (poly 0x07) for BQ76925 I2C PEC
    Src/bms_core.c     # MCU-agnostic BMS core orchestration
)

# Expose library/bms/Inc publicly so any linking target can include BMS core headers
target_include_directories(lib_bms PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/Inc"
)

# Enforce C99 standard independently of consumer targets
target_compile_features(lib_bms PUBLIC c_std_99)
