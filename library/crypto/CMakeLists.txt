# Build the freestanding classical cryptography library as a static archive (no HAL or libc dependency)
add_library(lib_crypto STATIC
    Src/crypto.c  # Caesar, ROT13, monoalphabetic, and polyalphabetic (Vigenere) ciphers + header codec
)

# Expose library/crypto/Inc publicly so any linking target can #include "crypto.h"
target_include_directories(lib_crypto PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/Inc"
)

# Enforce C99 standard on the crypto library independently of consumer targets
target_compile_features(lib_crypto PUBLIC c_std_99)
