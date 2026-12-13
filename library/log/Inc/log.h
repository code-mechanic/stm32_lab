/**
 * @file    log.h
 * @brief   Freestanding C99 logging module with zero standard-library dependencies.
 *
 * Designed for embedded STM32 applications without <stdio.h>, <string.h>, or
 * libc heap/syscall overhead. Output bytes are emitted through a user-supplied
 * transport callback (e.g., UART, RTT, ITM, ring buffer).
 */

#ifndef LIB_LOG_H
#define LIB_LOG_H

#ifdef __cplusplus
extern "C" {
#endif

// +--------------------------------------------------------------------------+
// |                                  Includes                                |
// +--------------------------------------------------------------------------+

#include <stddef.h>
#include <stdint.h>

// +--------------------------------------------------------------------------+
// |                         Public Definitions and Macros                    |
// +--------------------------------------------------------------------------+

/**
 * @brief Compile-time maximum log level ceiling.
 *
 * Calls above LOG_MAX_LEVEL via LOG_* macros compile away cleanly.
 * Override at build time with -DLOG_MAX_LEVEL=LOG_LEVEL_INFO, etc.
 */
#ifndef LOG_MAX_LEVEL
#define LOG_MAX_LEVEL LOG_LEVEL_DEBUG
#endif

#if LOG_MAX_LEVEL >= LOG_LEVEL_ERROR
#define LOG_E(tag, msg) log_msg(LOG_LEVEL_ERROR, (tag), (msg))
#else
#define LOG_E(tag, msg) do { (void)(tag); (void)(msg); } while (0)
#endif

#if LOG_MAX_LEVEL >= LOG_LEVEL_WARN
#define LOG_W(tag, msg) log_msg(LOG_LEVEL_WARN, (tag), (msg))
#else
#define LOG_W(tag, msg) do { (void)(tag); (void)(msg); } while (0)
#endif

#if LOG_MAX_LEVEL >= LOG_LEVEL_INFO
#define LOG_I(tag, msg) log_msg(LOG_LEVEL_INFO, (tag), (msg))
#else
#define LOG_I(tag, msg) do { (void)(tag); (void)(msg); } while (0)
#endif

#if LOG_MAX_LEVEL >= LOG_LEVEL_DEBUG
#define LOG_D(tag, msg) log_msg(LOG_LEVEL_DEBUG, (tag), (msg))
#else
#define LOG_D(tag, msg) do { (void)(tag); (void)(msg); } while (0)
#endif

#define LOG_U32(level, tag, label, value) \
    do { if ((level) <= LOG_MAX_LEVEL) { log_u32((level), (tag), (label), (value)); } } while (0)

#define LOG_I32(level, tag, label, value) \
    do { if ((level) <= LOG_MAX_LEVEL) { log_i32((level), (tag), (label), (value)); } } while (0)

#define LOG_HEX32(level, tag, label, value) \
    do { if ((level) <= LOG_MAX_LEVEL) { log_hex32((level), (tag), (label), (value)); } } while (0)

// +--------------------------------------------------------------------------+
// |                             Public Typedef enums                         |
// +--------------------------------------------------------------------------+

/**
 * @brief Runtime and compile-time log severity levels.
 */
typedef enum
{
    LOG_LEVEL_NONE  = 0, /**< Logging disabled */
    LOG_LEVEL_ERROR = 1, /**< Critical errors */
    LOG_LEVEL_WARN  = 2, /**< Recoverable warnings */
    LOG_LEVEL_INFO  = 3, /**< Normal operational milestones */
    LOG_LEVEL_DEBUG = 4  /**< Verbose diagnostic output */
} log_level_t;

// +--------------------------------------------------------------------------+
// |                            Public Typedef structs                        |
// +--------------------------------------------------------------------------+

/**
 * @brief Transport callback used to transmit formatted log bytes.
 *
 * @param data Pointer to byte buffer to transmit.
 * @param len  Number of valid bytes in @p data.
 */
typedef void (*log_write_fn)(const uint8_t *data, uint16_t len);

/**
 * @brief Optional timestamp callback returning milliseconds (e.g., HAL_GetTick).
 *
 * @return Current monotonic tick count in milliseconds.
 */
typedef uint32_t (*log_tick_fn)(void);

// +--------------------------------------------------------------------------+
// |                             Externed variables                           |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                            Public Inline Functions                       |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                          Public Functions Prototypes                     |
// +--------------------------------------------------------------------------+

/**
 * @brief Initialize the logging module with transport and optional tick source.
 *
 * @param write_fn Byte transmission callback (required for any output).
 * @param tick_fn  Millisecond tick callback, or NULL to omit timestamps.
 */
void log_init(log_write_fn write_fn, log_tick_fn tick_fn);

/**
 * @brief Set the active runtime log filter level.
 *
 * @param level Messages more verbose than @p level will be suppressed.
 */
void log_set_level(log_level_t level);

/**
 * @brief Query the active runtime log filter level.
 *
 * @return Current runtime log level.
 */
log_level_t log_get_level(void);

/**
 * @brief Write an unformatted null-terminated string directly to the transport.
 *
 * @param str Null-terminated C string (ignored if NULL).
 */
void log_raw(const char *str);

/**
 * @brief Emit a formatted text log line: "[<tick> ms] [<LVL>] [<tag>] <msg>\r\n".
 *
 * @param level Severity level of the message.
 * @param tag   Short subsystem tag (e.g., "MAIN", "UART").
 * @param msg   Null-terminated message string.
 */
void log_msg(log_level_t level, const char *tag, const char *msg);

/**
 * @brief Emit a log line containing an unsigned 32-bit decimal value.
 *
 * @param level Severity level of the message.
 * @param tag   Short subsystem tag.
 * @param label Descriptive label printed before the value.
 * @param value Unsigned 32-bit integer value.
 */
void log_u32(log_level_t level, const char *tag, const char *label, uint32_t value);

/**
 * @brief Emit a log line containing a signed 32-bit decimal value.
 *
 * @param level Severity level of the message.
 * @param tag   Short subsystem tag.
 * @param label Descriptive label printed before the value.
 * @param value Signed 32-bit integer value.
 */
void log_i32(log_level_t level, const char *tag, const char *label, int32_t value);

/**
 * @brief Emit a log line containing an 8-digit 0x-prefixed hexadecimal value.
 *
 * @param level Severity level of the message.
 * @param tag   Short subsystem tag.
 * @param label Descriptive label printed before the value.
 * @param value 32-bit value formatted as 0xXXXXXXXX.
 */
void log_hex32(log_level_t level, const char *tag, const char *label, uint32_t value);

#ifdef __cplusplus
}
#endif

#endif // LIB_LOG_H
