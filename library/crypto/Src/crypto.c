/**
 * @file    crypto.c
 * @brief   Freestanding C99 classical cryptography and frame header implementation.
 */

// +--------------------------------------------------------------------------+
// |                                  Includes                                |
// +--------------------------------------------------------------------------+

#include "crypto.h"

// +--------------------------------------------------------------------------+
// |                             Externed variables                           |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                          Private Definitions and Macros                  |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                             Private Typedef enums                        |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                             Private Typedef structs                      |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                          Private Variable Declarations                   |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                          Global Variable Declarations                    |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                          Private Functions Prototypes                    |
// +--------------------------------------------------------------------------+

static uint8_t is_upper(uint8_t ch);
static uint8_t is_lower(uint8_t ch);
static uint8_t to_alpha_index(uint8_t ch, uint8_t *valid);
static uint8_t shift_char(uint8_t ch, uint8_t shift, uint8_t decrypt);
static crypto_status_t validate_mono_key(const uint8_t *key, uint8_t key_len);
static crypto_status_t validate_poly_key(const uint8_t *key, uint8_t key_len);
static crypto_status_t caesar_transform(const uint8_t *in, uint8_t *out, size_t len,
                                        uint8_t shift, uint8_t decrypt);
static crypto_status_t poly_transform(const uint8_t *in, uint8_t *out, size_t len,
                                      const uint8_t *key, size_t key_len, uint8_t decrypt);

// +--------------------------------------------------------------------------+
// |                          Public Functions Definitions                    |
// +--------------------------------------------------------------------------+

crypto_status_t crypto_caesar_encrypt(const uint8_t *in, uint8_t *out, size_t len, uint8_t shift)
{
    return caesar_transform(in, out, len, shift, 0U);
}

crypto_status_t crypto_caesar_decrypt(const uint8_t *in, uint8_t *out, size_t len, uint8_t shift)
{
    return caesar_transform(in, out, len, shift, 1U);
}

crypto_status_t crypto_rot13_encrypt(const uint8_t *in, uint8_t *out, size_t len)
{
    return caesar_transform(in, out, len, CRYPTO_ROT13_SHIFT, 0U);
}

crypto_status_t crypto_rot13_decrypt(const uint8_t *in, uint8_t *out, size_t len)
{
    return caesar_transform(in, out, len, CRYPTO_ROT13_SHIFT, 1U);
}

crypto_status_t crypto_mono_encrypt(const uint8_t *in, uint8_t *out, size_t len,
                                    const uint8_t key[CRYPTO_ALPHABET_LEN])
{
    uint8_t map[CRYPTO_ALPHABET_LEN];
    crypto_status_t status;
    size_t i;

    if ((key == NULL) || ((len > 0U) && ((in == NULL) || (out == NULL))))
    {
        return CRYPTO_ERR_NULL;
    }

    status = validate_mono_key(key, CRYPTO_ALPHABET_LEN);
    if (status != CRYPTO_OK)
    {
        return status;
    }

    for (i = 0U; i < CRYPTO_ALPHABET_LEN; i++)
    {
        uint8_t valid = 0U;
        map[i] = to_alpha_index(key[i], &valid);
    }

    for (i = 0U; i < len; i++)
    {
        uint8_t ch = in[i];
        if (is_upper(ch) != 0U)
        {
            out[i] = (uint8_t)('A' + map[(uint8_t)(ch - 'A')]);
        }
        else if (is_lower(ch) != 0U)
        {
            out[i] = (uint8_t)('a' + map[(uint8_t)(ch - 'a')]);
        }
        else
        {
            out[i] = ch;
        }
    }

    return CRYPTO_OK;
}

crypto_status_t crypto_mono_decrypt(const uint8_t *in, uint8_t *out, size_t len,
                                    const uint8_t key[CRYPTO_ALPHABET_LEN])
{
    uint8_t inv_map[CRYPTO_ALPHABET_LEN];
    crypto_status_t status;
    size_t i;

    if ((key == NULL) || ((len > 0U) && ((in == NULL) || (out == NULL))))
    {
        return CRYPTO_ERR_NULL;
    }

    status = validate_mono_key(key, CRYPTO_ALPHABET_LEN);
    if (status != CRYPTO_OK)
    {
        return status;
    }

    for (i = 0U; i < CRYPTO_ALPHABET_LEN; i++)
    {
        uint8_t valid = 0U;
        uint8_t cipher_idx = to_alpha_index(key[i], &valid);
        inv_map[cipher_idx] = (uint8_t)i;
    }

    for (i = 0U; i < len; i++)
    {
        uint8_t ch = in[i];
        if (is_upper(ch) != 0U)
        {
            out[i] = (uint8_t)('A' + inv_map[(uint8_t)(ch - 'A')]);
        }
        else if (is_lower(ch) != 0U)
        {
            out[i] = (uint8_t)('a' + inv_map[(uint8_t)(ch - 'a')]);
        }
        else
        {
            out[i] = ch;
        }
    }

    return CRYPTO_OK;
}

crypto_status_t crypto_poly_encrypt(const uint8_t *in, uint8_t *out, size_t len,
                                    const uint8_t *key, size_t key_len)
{
    return poly_transform(in, out, len, key, key_len, 0U);
}

crypto_status_t crypto_poly_decrypt(const uint8_t *in, uint8_t *out, size_t len,
                                    const uint8_t *key, size_t key_len)
{
    return poly_transform(in, out, len, key, key_len, 1U);
}

crypto_status_t crypto_validate_header(const crypto_header_t *hdr)
{
    if (hdr == NULL)
    {
        return CRYPTO_ERR_NULL;
    }

    if ((hdr->magic[0] != CRYPTO_MAGIC_0) ||
        (hdr->magic[1] != CRYPTO_MAGIC_1) ||
        (hdr->magic[2] != CRYPTO_MAGIC_2) ||
        (hdr->magic[3] != CRYPTO_MAGIC_3))
    {
        return CRYPTO_ERR_INVALID_MAGIC;
    }

    switch (hdr->cipher_type)
    {
        case CRYPTO_CIPHER_CAESAR:
            if ((hdr->key_len != 1U) || (hdr->key[0] >= CRYPTO_ALPHABET_LEN))
            {
                return CRYPTO_ERR_INVALID_KEY;
            }
            return CRYPTO_OK;

        case CRYPTO_CIPHER_ROT13:
            if ((hdr->key_len != 1U) || (hdr->key[0] != CRYPTO_ROT13_SHIFT))
            {
                return CRYPTO_ERR_INVALID_KEY;
            }
            return CRYPTO_OK;

        case CRYPTO_CIPHER_MONO:
            return validate_mono_key(hdr->key, hdr->key_len);

        case CRYPTO_CIPHER_POLY:
            return validate_poly_key(hdr->key, hdr->key_len);

        default:
            return CRYPTO_ERR_INVALID_TYPE;
    }
}

crypto_status_t crypto_parse_header(const uint8_t *buf, size_t len, crypto_header_t *hdr)
{
    size_t i;

    if ((buf == NULL) || (hdr == NULL))
    {
        return CRYPTO_ERR_NULL;
    }

    if (len < CRYPTO_HEADER_SIZE)
    {
        return CRYPTO_ERR_BUF_TOO_SMALL;
    }

    hdr->magic[0]    = buf[0];
    hdr->magic[1]    = buf[1];
    hdr->magic[2]    = buf[2];
    hdr->magic[3]    = buf[3];
    hdr->cipher_type = buf[4];
    hdr->key_len     = buf[5];
    hdr->payload_len = (uint16_t)((uint16_t)buf[6] | ((uint16_t)buf[7] << 8U));

    for (i = 0U; i < CRYPTO_MAX_KEY_LEN; i++)
    {
        hdr->key[i] = buf[8U + i];
    }

    return crypto_validate_header(hdr);
}

crypto_status_t crypto_encode_header(const crypto_header_t *hdr, uint8_t *buf, size_t buf_len)
{
    crypto_status_t status;
    size_t i;

    if ((hdr == NULL) || (buf == NULL))
    {
        return CRYPTO_ERR_NULL;
    }

    if (buf_len < CRYPTO_HEADER_SIZE)
    {
        return CRYPTO_ERR_BUF_TOO_SMALL;
    }

    status = crypto_validate_header(hdr);
    if (status != CRYPTO_OK)
    {
        return status;
    }

    buf[0] = hdr->magic[0];
    buf[1] = hdr->magic[1];
    buf[2] = hdr->magic[2];
    buf[3] = hdr->magic[3];
    buf[4] = hdr->cipher_type;
    buf[5] = hdr->key_len;
    buf[6] = (uint8_t)(hdr->payload_len & 0xFFU);
    buf[7] = (uint8_t)((hdr->payload_len >> 8U) & 0xFFU);

    for (i = 0U; i < CRYPTO_MAX_KEY_LEN; i++)
    {
        buf[8U + i] = (i < hdr->key_len) ? hdr->key[i] : 0U;
    }

    return CRYPTO_OK;
}

crypto_status_t crypto_encrypt(const crypto_header_t *hdr, const uint8_t *in, uint8_t *out)
{
    crypto_status_t status = crypto_validate_header(hdr);
    if (status != CRYPTO_OK)
    {
        return status;
    }

    switch (hdr->cipher_type)
    {
        case CRYPTO_CIPHER_CAESAR:
            return crypto_caesar_encrypt(in, out, hdr->payload_len, hdr->key[0]);

        case CRYPTO_CIPHER_ROT13:
            return crypto_rot13_encrypt(in, out, hdr->payload_len);

        case CRYPTO_CIPHER_MONO:
            return crypto_mono_encrypt(in, out, hdr->payload_len, hdr->key);

        case CRYPTO_CIPHER_POLY:
            return crypto_poly_encrypt(in, out, hdr->payload_len, hdr->key, hdr->key_len);

        default:
            return CRYPTO_ERR_INVALID_TYPE;
    }
}

crypto_status_t crypto_decrypt(const crypto_header_t *hdr, const uint8_t *in, uint8_t *out)
{
    crypto_status_t status = crypto_validate_header(hdr);
    if (status != CRYPTO_OK)
    {
        return status;
    }

    switch (hdr->cipher_type)
    {
        case CRYPTO_CIPHER_CAESAR:
            return crypto_caesar_decrypt(in, out, hdr->payload_len, hdr->key[0]);

        case CRYPTO_CIPHER_ROT13:
            return crypto_rot13_decrypt(in, out, hdr->payload_len);

        case CRYPTO_CIPHER_MONO:
            return crypto_mono_decrypt(in, out, hdr->payload_len, hdr->key);

        case CRYPTO_CIPHER_POLY:
            return crypto_poly_decrypt(in, out, hdr->payload_len, hdr->key, hdr->key_len);

        default:
            return CRYPTO_ERR_INVALID_TYPE;
    }
}

const char *crypto_cipher_name(uint8_t cipher_type)
{
    switch (cipher_type)
    {
        case CRYPTO_CIPHER_CAESAR: return "Caesar";
        case CRYPTO_CIPHER_ROT13:  return "ROT13";
        case CRYPTO_CIPHER_MONO:   return "Monoalphabetic";
        case CRYPTO_CIPHER_POLY:   return "Polyalphabetic (Vigenere)";
        default:                   return "Unknown";
    }
}

const char *crypto_status_str(crypto_status_t status)
{
    switch (status)
    {
        case CRYPTO_OK:                return "OK";
        case CRYPTO_ERR_NULL:          return "NULL pointer";
        case CRYPTO_ERR_INVALID_MAGIC: return "Invalid header magic";
        case CRYPTO_ERR_INVALID_TYPE:  return "Invalid cipher type";
        case CRYPTO_ERR_INVALID_KEY:   return "Invalid cipher key";
        case CRYPTO_ERR_BUF_TOO_SMALL: return "Buffer too small";
        default:                       return "Unknown error";
    }
}

// +--------------------------------------------------------------------------+
// |                          Private Functions Definitions                   |
// +--------------------------------------------------------------------------+

static uint8_t is_upper(uint8_t ch)
{
    return ((ch >= (uint8_t)'A') && (ch <= (uint8_t)'Z')) ? 1U : 0U;
}

static uint8_t is_lower(uint8_t ch)
{
    return ((ch >= (uint8_t)'a') && (ch <= (uint8_t)'z')) ? 1U : 0U;
}

static uint8_t to_alpha_index(uint8_t ch, uint8_t *valid)
{
    if (is_upper(ch) != 0U)
    {
        *valid = 1U;
        return (uint8_t)(ch - (uint8_t)'A');
    }
    if (is_lower(ch) != 0U)
    {
        *valid = 1U;
        return (uint8_t)(ch - (uint8_t)'a');
    }
    *valid = 0U;
    return 0U;
}

static uint8_t shift_char(uint8_t ch, uint8_t shift, uint8_t decrypt)
{
    uint8_t k = (uint8_t)(shift % CRYPTO_ALPHABET_LEN);
    uint8_t x;
    uint8_t base;

    if (is_upper(ch) != 0U)
    {
        base = (uint8_t)'A';
    }
    else if (is_lower(ch) != 0U)
    {
        base = (uint8_t)'a';
    }
    else
    {
        return ch;
    }

    x = (uint8_t)(ch - base);
    if (decrypt != 0U)
    {
        x = (uint8_t)((x + CRYPTO_ALPHABET_LEN - k) % CRYPTO_ALPHABET_LEN);
    }
    else
    {
        x = (uint8_t)((x + k) % CRYPTO_ALPHABET_LEN);
    }

    return (uint8_t)(base + x);
}

static crypto_status_t validate_mono_key(const uint8_t *key, uint8_t key_len)
{
    uint8_t seen[CRYPTO_ALPHABET_LEN];
    size_t i;

    if (key == NULL)
    {
        return CRYPTO_ERR_NULL;
    }

    if (key_len != CRYPTO_ALPHABET_LEN)
    {
        return CRYPTO_ERR_INVALID_KEY;
    }

    for (i = 0U; i < CRYPTO_ALPHABET_LEN; i++)
    {
        seen[i] = 0U;
    }

    for (i = 0U; i < CRYPTO_ALPHABET_LEN; i++)
    {
        uint8_t valid = 0U;
        uint8_t idx = to_alpha_index(key[i], &valid);
        if ((valid == 0U) || (seen[idx] != 0U))
        {
            return CRYPTO_ERR_INVALID_KEY;
        }
        seen[idx] = 1U;
    }

    return CRYPTO_OK;
}

static crypto_status_t validate_poly_key(const uint8_t *key, uint8_t key_len)
{
    size_t i;

    if (key == NULL)
    {
        return CRYPTO_ERR_NULL;
    }

    if ((key_len == 0U) || (key_len > CRYPTO_MAX_KEY_LEN))
    {
        return CRYPTO_ERR_INVALID_KEY;
    }

    for (i = 0U; i < key_len; i++)
    {
        uint8_t valid = 0U;
        (void)to_alpha_index(key[i], &valid);
        if (valid == 0U)
        {
            return CRYPTO_ERR_INVALID_KEY;
        }
    }

    return CRYPTO_OK;
}

static crypto_status_t caesar_transform(const uint8_t *in, uint8_t *out, size_t len,
                                        uint8_t shift, uint8_t decrypt)
{
    size_t i;

    if ((len > 0U) && ((in == NULL) || (out == NULL)))
    {
        return CRYPTO_ERR_NULL;
    }

    for (i = 0U; i < len; i++)
    {
        out[i] = shift_char(in[i], shift, decrypt);
    }

    return CRYPTO_OK;
}

static crypto_status_t poly_transform(const uint8_t *in, uint8_t *out, size_t len,
                                      const uint8_t *key, size_t key_len, uint8_t decrypt)
{
    crypto_status_t status;
    size_t i;
    size_t ki = 0U;

    if ((key == NULL) || ((len > 0U) && ((in == NULL) || (out == NULL))))
    {
        return CRYPTO_ERR_NULL;
    }

    if (key_len > CRYPTO_MAX_KEY_LEN)
    {
        return CRYPTO_ERR_INVALID_KEY;
    }

    status = validate_poly_key(key, (uint8_t)key_len);
    if (status != CRYPTO_OK)
    {
        return status;
    }

    for (i = 0U; i < len; i++)
    {
        uint8_t ch = in[i];
        if ((is_upper(ch) != 0U) || (is_lower(ch) != 0U))
        {
            uint8_t valid = 0U;
            uint8_t shift = to_alpha_index(key[ki % key_len], &valid);
            out[i] = shift_char(ch, shift, decrypt);
            ki++;
        }
        else
        {
            out[i] = ch;
        }
    }

    return CRYPTO_OK;
}

// +--------------------------------------------------------------------------+
// |                           Private Callback Handlers                      |
// +--------------------------------------------------------------------------+
