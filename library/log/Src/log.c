/**
 * @file    log.c
 * @brief   Freestanding C99 logging implementation with zero libc dependencies.
 */

// +--------------------------------------------------------------------------+
// |                                  Includes                                |
// +--------------------------------------------------------------------------+

#include "log.h"

// +--------------------------------------------------------------------------+
// |                             Externed variables                           |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                          Private Definitions and Macros                  |
// +--------------------------------------------------------------------------+

#define LOG_LINE_BUF_SIZE 160U

// +--------------------------------------------------------------------------+
// |                             Private Typedef enums                        |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                             Private Typedef structs                      |
// +--------------------------------------------------------------------------+

typedef struct
{
    uint8_t  data[LOG_LINE_BUF_SIZE];
    uint16_t len;
} log_buf_t;

typedef struct
{
    log_write_fn write_fn;
    log_tick_fn  tick_fn;
    log_level_t  runtime_level;
} log_state_t;

// +--------------------------------------------------------------------------+
// |                          Private Variable Declarations                   |
// +--------------------------------------------------------------------------+

static log_state_t g_log = {
    NULL,
    NULL,
    LOG_LEVEL_INFO
};

// +--------------------------------------------------------------------------+
// |                          Global Variable Declarations                    |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                          Private Functions Prototypes                    |
// +--------------------------------------------------------------------------+

static uint16_t buf_remaining(const log_buf_t *buf);
static void buf_append_char(log_buf_t *buf, char ch);
static void buf_append_str(log_buf_t *buf, const char *str);
static void buf_append_u32(log_buf_t *buf, uint32_t value);
static void buf_append_i32(log_buf_t *buf, int32_t value);
static void buf_append_hex32(log_buf_t *buf, uint32_t value);
static const char *level_to_str(log_level_t level);
static uint8_t should_log(log_level_t level);
static void buf_begin_line(log_buf_t *buf, log_level_t level, const char *tag);
static void buf_flush_line(log_buf_t *buf);

// +--------------------------------------------------------------------------+
// |                          Public Functions Definitions                    |
// +--------------------------------------------------------------------------+

void log_init(log_write_fn write_fn, log_tick_fn tick_fn)
{
    g_log.write_fn = write_fn;
    g_log.tick_fn  = tick_fn;
}

void log_set_level(log_level_t level)
{
    g_log.runtime_level = level;
}

log_level_t log_get_level(void)
{
    return g_log.runtime_level;
}

void log_raw(const char *str)
{
    uint16_t len = 0U;
    const uint8_t *ptr;

    if ((g_log.write_fn == NULL) || (str == NULL))
    {
        return;
    }

    ptr = (const uint8_t *)str;
    while (str[len] != '\0')
    {
        len++;
    }

    if (len > 0U)
    {
        g_log.write_fn(ptr, len);
    }
}

void log_msg(log_level_t level, const char *tag, const char *msg)
{
    log_buf_t buf;

    if (should_log(level) == 0U)
    {
        return;
    }

    buf_begin_line(&buf, level, tag);
    buf_append_str(&buf, msg);
    buf_flush_line(&buf);
}

void log_u32(log_level_t level, const char *tag, const char *label, uint32_t value)
{
    log_buf_t buf;

    if (should_log(level) == 0U)
    {
        return;
    }

    buf_begin_line(&buf, level, tag);
    buf_append_str(&buf, label);
    buf_append_u32(&buf, value);
    buf_flush_line(&buf);
}

void log_i32(log_level_t level, const char *tag, const char *label, int32_t value)
{
    log_buf_t buf;

    if (should_log(level) == 0U)
    {
        return;
    }

    buf_begin_line(&buf, level, tag);
    buf_append_str(&buf, label);
    buf_append_i32(&buf, value);
    buf_flush_line(&buf);
}

void log_hex32(log_level_t level, const char *tag, const char *label, uint32_t value)
{
    log_buf_t buf;

    if (should_log(level) == 0U)
    {
        return;
    }

    buf_begin_line(&buf, level, tag);
    buf_append_str(&buf, label);
    buf_append_hex32(&buf, value);
    buf_flush_line(&buf);
}

// +--------------------------------------------------------------------------+
// |                          Private Functions Definitions                   |
// +--------------------------------------------------------------------------+

static uint16_t buf_remaining(const log_buf_t *buf)
{
    /* Reserve 2 bytes so append helpers always leave room for trailing "\r\n". */
    const uint16_t max_payload = (uint16_t)(LOG_LINE_BUF_SIZE - 2U);
    if (buf->len >= max_payload)
    {
        return 0U;
    }
    return (uint16_t)(max_payload - buf->len);
}

static void buf_append_char(log_buf_t *buf, char ch)
{
    if (buf_remaining(buf) > 0U)
    {
        buf->data[buf->len++] = (uint8_t)ch;
    }
}

static void buf_append_str(log_buf_t *buf, const char *str)
{
    if (str == NULL)
    {
        return;
    }

    while ((*str != '\0') && (buf_remaining(buf) > 0U))
    {
        buf->data[buf->len++] = (uint8_t)(*str++);
    }
}

static void buf_append_u32(log_buf_t *buf, uint32_t value)
{
    char digits[10];
    uint8_t count = 0U;

    if (value == 0U)
    {
        buf_append_char(buf, '0');
        return;
    }

    while (value > 0U)
    {
        digits[count++] = (char)('0' + (value % 10U));
        value /= 10U;
    }

    while (count > 0U)
    {
        buf_append_char(buf, digits[--count]);
    }
}

static void buf_append_i32(log_buf_t *buf, int32_t value)
{
    uint32_t magnitude;

    if (value < 0)
    {
        buf_append_char(buf, '-');
        /* Cast via uint32_t before negation to handle INT32_MIN without UB. */
        magnitude = (uint32_t)(-(value + 1)) + 1U;
    }
    else
    {
        magnitude = (uint32_t)value;
    }

    buf_append_u32(buf, magnitude);
}

static void buf_append_hex32(log_buf_t *buf, uint32_t value)
{
    static const char hex_digits[] = "0123456789ABCDEF";
    int8_t shift;

    buf_append_str(buf, "0x");
    for (shift = 28; shift >= 0; shift = (int8_t)(shift - 4))
    {
        uint8_t nibble = (uint8_t)((value >> (uint8_t)shift) & 0x0FU);
        buf_append_char(buf, hex_digits[nibble]);
    }
}

static const char *level_to_str(log_level_t level)
{
    switch (level)
    {
        case LOG_LEVEL_ERROR: return "ERR ";
        case LOG_LEVEL_WARN:  return "WARN";
        case LOG_LEVEL_INFO:  return "INFO";
        case LOG_LEVEL_DEBUG: return "DBG ";
        case LOG_LEVEL_NONE:
        default:              return "----";
    }
}

static uint8_t should_log(log_level_t level)
{
    if ((g_log.write_fn == NULL) || (level == LOG_LEVEL_NONE))
    {
        return 0U;
    }
    if ((level > g_log.runtime_level) || (level > (log_level_t)LOG_MAX_LEVEL))
    {
        return 0U;
    }
    return 1U;
}

static void buf_begin_line(log_buf_t *buf, log_level_t level, const char *tag)
{
    buf->len = 0U;

    if (g_log.tick_fn != NULL)
    {
        buf_append_char(buf, '[');
        buf_append_u32(buf, g_log.tick_fn());
        buf_append_str(buf, " ms] ");
    }

    buf_append_char(buf, '[');
    buf_append_str(buf, level_to_str(level));
    buf_append_str(buf, "] [");
    buf_append_str(buf, (tag != NULL) ? tag : "-");
    buf_append_str(buf, "] ");
}

static void buf_flush_line(log_buf_t *buf)
{
    /* Direct writes bypass buf_remaining() because 2 bytes are reserved for CRLF. */
    buf->data[buf->len++] = (uint8_t)'\r';
    buf->data[buf->len++] = (uint8_t)'\n';
    g_log.write_fn(buf->data, buf->len);
}

// +--------------------------------------------------------------------------+
// |                           Private Callback Handlers                      |
// +--------------------------------------------------------------------------+
