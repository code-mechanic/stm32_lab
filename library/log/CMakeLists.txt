# Build the freestanding custom logging library as a static archive (no HAL or libc dependency)
add_library(lib_log STATIC
    Src/log.c  # Custom C99 logger using transport/tick function pointers
)

# Expose library/log/Inc publicly so any linking target (application or middleware) can #include "log.h"
target_include_directories(lib_log PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/Inc"
)

# Enforce C99 standard on the log library independently of consumer targets
target_compile_features(lib_log PUBLIC c_std_99)
