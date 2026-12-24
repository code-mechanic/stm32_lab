/**
 * @file    bms_crc.h
 * @brief   CRC-8 helper for TI BQ76925 I2C packet error checking.
 *
 * Polynomial: x^8 + x^2 + x + 1 (0x07), initial value 0x00, MSB-first,
 * per TI BQ76925 datasheet SLUSAM9E Section 8.5.1.
 */

#ifndef LIB_BMS_CRC_H
#define LIB_BMS_CRC_H

#ifdef __cplusplus
extern "C" {
#endif

// +--------------------------------------------------------------------------+
// |                                  Includes                                |
// +--------------------------------------------------------------------------+

#include <stddef.h>
#include <stdint.h>

// +--------------------------------------------------------------------------+
// |                          Public Functions Prototypes                     |
// +--------------------------------------------------------------------------+

/**
 * @brief Compute CRC-8 (poly 0x07, init 0x00) over a byte buffer.
 *
 * @param p_data Pointer to input byte buffer (may be NULL if len == 0).
 * @param len    Number of bytes to process.
 * @return Computed 8-bit CRC value.
 */
uint8_t bms_crc_calc8(const uint8_t *p_data, size_t len);

#ifdef __cplusplus
}
#endif

#endif // LIB_BMS_CRC_H
