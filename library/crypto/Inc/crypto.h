/**
 * @file    crypto.h
 * @brief   Freestanding C99 classical cryptography library and UART frame header codec.
 *
 * Implements Caesar, ROT13, Monoalphabetic substitution, and Polyalphabetic
 * (Vigenere) ciphers with zero standard-library or HAL dependencies.
 *
 * Binary Frame Format (little-endian):
 *   Offset  Size  Field        Description
 *   ------  ----  -----------  ----------------------------------------------
 *   0       4     magic        ASCII "CRYP" (0x43, 0x52, 0x59, 0x50)
 *   4       1     cipher_type  crypto_cipher_type_t (1..4)
 *   5       1     key_len      Number of valid bytes in key[]
 *   6       2     payload_len  Length of encrypted payload in bytes (uint16 LE)
 *   8       32    key          Cipher key bytes (zero-padded)
 *   40      N     payload      Encrypted payload bytes (N = payload_len)
 */

#ifndef LIB_CRYPTO_H
#define LIB_CRYPTO_H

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

/** Frame synchronization magic bytes: ASCII "CRYP". */
#define CRYPTO_MAGIC_0          ((uint8_t)'C')
#define CRYPTO_MAGIC_1          ((uint8_t)'R')
#define CRYPTO_MAGIC_2          ((uint8_t)'Y')
#define CRYPTO_MAGIC_3          ((uint8_t)'P')
#define CRYPTO_MAGIC_LEN        (4U)

/** Alphabet length for A-Z / a-z classical ciphers. */
#define CRYPTO_ALPHABET_LEN     (26U)

/** Fixed shift used by ROT13. */
#define CRYPTO_ROT13_SHIFT      (13U)

/** Maximum key length stored in the frame header. */
#define CRYPTO_MAX_KEY_LEN      (32U)

/** Serialized size of crypto_header_t on the wire (bytes). */
#define CRYPTO_HEADER_SIZE      (40U)

// +--------------------------------------------------------------------------+
// |                             Public Typedef enums                         |
// +--------------------------------------------------------------------------+

/**
 * @brief Supported classical cipher identifiers (wire values).
 */
typedef enum
{
    CRYPTO_CIPHER_CAESAR = 1U, /**< Caesar shift cipher (key: 1-byte shift 0..25) */
    CRYPTO_CIPHER_ROT13  = 2U, /**< ROT13 cipher (key: 1-byte fixed shift 13) */
    CRYPTO_CIPHER_MONO   = 3U, /**< Monoalphabetic substitution (key: 26-letter permutation) */
    CRYPTO_CIPHER_POLY   = 4U  /**< Polyalphabetic / Vigenere (key: 1..32 letter keyword) */
} crypto_cipher_type_t;

/**
 * @brief Status codes returned by cryptography and header codec routines.
 */
typedef enum
{
    CRYPTO_OK                = 0, /**< Operation succeeded */
    CRYPTO_ERR_NULL          = 1, /**< Unexpected NULL pointer */
    CRYPTO_ERR_INVALID_MAGIC = 2, /**< Frame header magic mismatch */
    CRYPTO_ERR_INVALID_TYPE  = 3, /**< Unknown cipher_type value */
    CRYPTO_ERR_INVALID_KEY   = 4, /**< Key length or content is invalid for the cipher */
    CRYPTO_ERR_BUF_TOO_SMALL = 5  /**< Supplied buffer is smaller than required */
} crypto_status_t;

// +--------------------------------------------------------------------------+
// |                            Public Typedef structs                        |
// +--------------------------------------------------------------------------+

/**
 * @brief Decoded frame header describing the cipher type, key, and payload size.
 */
typedef struct
{
    uint8_t  magic[CRYPTO_MAGIC_LEN]; /**< Expected: "CRYP" */
    uint8_t  cipher_type;             /**< Value from crypto_cipher_type_t */
    uint8_t  key_len;                 /**< Number of valid bytes in @ref key */
    uint16_t payload_len;             /**< Byte length of following payload */
    uint8_t  key[CRYPTO_MAX_KEY_LEN]; /**< Raw key bytes (zero-padded) */
} crypto_header_t;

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
 * @brief Encrypt bytes using the Caesar cipher (preserves case and non-letters).
 *
 * @param in    Input plaintext buffer.
 * @param out   Output ciphertext buffer (may alias @p in).
 * @param len   Number of bytes to process.
 * @param shift Shift count (reduced modulo 26).
 * @return CRYPTO_OK on success, CRYPTO_ERR_NULL if pointers are NULL with len > 0.
 */
crypto_status_t crypto_caesar_encrypt(const uint8_t *in, uint8_t *out, size_t len, uint8_t shift);

/**
 * @brief Decrypt bytes using the Caesar cipher (preserves case and non-letters).
 *
 * @param in    Input ciphertext buffer.
 * @param out   Output plaintext buffer (may alias @p in).
 * @param len   Number of bytes to process.
 * @param shift Shift count (reduced modulo 26).
 * @return CRYPTO_OK on success, CRYPTO_ERR_NULL if pointers are NULL with len > 0.
 */
crypto_status_t crypto_caesar_decrypt(const uint8_t *in, uint8_t *out, size_t len, uint8_t shift);

/**
 * @brief Encrypt bytes using ROT13 (equivalent to Caesar with shift 13).
 */
crypto_status_t crypto_rot13_encrypt(const uint8_t *in, uint8_t *out, size_t len);

/**
 * @brief Decrypt bytes using ROT13 (equivalent to Caesar with shift 13).
 */
crypto_status_t crypto_rot13_decrypt(const uint8_t *in, uint8_t *out, size_t len);

/**
 * @brief Encrypt bytes using a monoalphabetic substitution cipher.
 *
 * @param in  Input plaintext buffer.
 * @param out Output ciphertext buffer (may alias @p in).
 * @param len Number of bytes to process.
 * @param key 26-byte ASCII alphabet permutation mapping 'A'..'Z' to cipher letters.
 * @return CRYPTO_OK on success, or an error code on invalid arguments/key.
 */
crypto_status_t crypto_mono_encrypt(const uint8_t *in, uint8_t *out, size_t len,
                                    const uint8_t key[CRYPTO_ALPHABET_LEN]);

/**
 * @brief Decrypt bytes using a monoalphabetic substitution cipher.
 *
 * @param in  Input ciphertext buffer.
 * @param out Output plaintext buffer (may alias @p in).
 * @param len Number of bytes to process.
 * @param key 26-byte ASCII alphabet permutation used during encryption.
 * @return CRYPTO_OK on success, or an error code on invalid arguments/key.
 */
crypto_status_t crypto_mono_decrypt(const uint8_t *in, uint8_t *out, size_t len,
                                    const uint8_t key[CRYPTO_ALPHABET_LEN]);

/**
 * @brief Encrypt bytes using a polyalphabetic (Vigenere) cipher.
 *
 * Keyword index advances on alphabetic characters only; non-letters pass through
 * unchanged and letter case is preserved.
 *
 * @param in      Input plaintext buffer.
 * @param out     Output ciphertext buffer (may alias @p in).
 * @param len     Number of bytes to process.
 * @param key     ASCII alphabetic keyword buffer.
 * @param key_len Length of @p key in bytes (1..CRYPTO_MAX_KEY_LEN).
 * @return CRYPTO_OK on success, or an error code on invalid arguments/key.
 */
crypto_status_t crypto_poly_encrypt(const uint8_t *in, uint8_t *out, size_t len,
                                    const uint8_t *key, size_t key_len);

/**
 * @brief Decrypt bytes using a polyalphabetic (Vigenere) cipher.
 *
 * @param in      Input ciphertext buffer.
 * @param out     Output plaintext buffer (may alias @p in).
 * @param len     Number of bytes to process.
 * @param key     ASCII alphabetic keyword buffer.
 * @param key_len Length of @p key in bytes (1..CRYPTO_MAX_KEY_LEN).
 * @return CRYPTO_OK on success, or an error code on invalid arguments/key.
 */
crypto_status_t crypto_poly_decrypt(const uint8_t *in, uint8_t *out, size_t len,
                                    const uint8_t *key, size_t key_len);

/**
 * @brief Validate magic bytes, cipher type, and key fields of a decoded header.
 */
crypto_status_t crypto_validate_header(const crypto_header_t *hdr);

/**
 * @brief Deserialize and validate a CRYPTO_HEADER_SIZE-byte wire buffer into @p hdr.
 */
crypto_status_t crypto_parse_header(const uint8_t *buf, size_t len, crypto_header_t *hdr);

/**
 * @brief Validate and serialize @p hdr into a CRYPTO_HEADER_SIZE-byte wire buffer.
 */
crypto_status_t crypto_encode_header(const crypto_header_t *hdr, uint8_t *buf, size_t buf_len);

/**
 * @brief Encrypt @p hdr->payload_len bytes according to @p hdr cipher type and key.
 */
crypto_status_t crypto_encrypt(const crypto_header_t *hdr, const uint8_t *in, uint8_t *out);

/**
 * @brief Decrypt @p hdr->payload_len bytes according to @p hdr cipher type and key.
 */
crypto_status_t crypto_decrypt(const crypto_header_t *hdr, const uint8_t *in, uint8_t *out);

/**
 * @brief Return a human-readable name for a cipher type identifier.
 */
const char *crypto_cipher_name(uint8_t cipher_type);

/**
 * @brief Return a human-readable description for a crypto_status_t code.
 */
const char *crypto_status_str(crypto_status_t status);

#ifdef __cplusplus
}
#endif

#endif // LIB_CRYPTO_H
