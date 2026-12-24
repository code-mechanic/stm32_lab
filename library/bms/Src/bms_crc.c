// +--------------------------------------------------------------------------+
// |                                  Includes                                |
// +--------------------------------------------------------------------------+

#include "bms_crc.h"

// +--------------------------------------------------------------------------+
// |                          Private Definitions and Macros                  |
// +--------------------------------------------------------------------------+

/** @brief CRC-8 polynomial x^8 + x^2 + x + 1 (BQ76925 SLUSAM9E Sec 8.5.1). */
#define BMS_CRC_POLY8               (0x07U)

// +--------------------------------------------------------------------------+
// |                          Public Functions Definitions                    |
// +--------------------------------------------------------------------------+

uint8_t bms_crc_calc8(const uint8_t *p_data, size_t len)
{
    uint8_t crc = 0x00U;

    if (p_data != NULL)
    {
        size_t byte_idx = 0U;
        for (byte_idx = 0U; byte_idx < len; byte_idx++)
        {
            uint8_t bit_idx = 0U;
            crc ^= p_data[byte_idx];
            for (bit_idx = 0U; bit_idx < 8U; bit_idx++)
            {
                if ((crc & 0x80U) != 0U)
                {
                    crc = (uint8_t)(((uint8_t)(crc << 1U)) ^ BMS_CRC_POLY8);
                }
                else
                {
                    crc = (uint8_t)(crc << 1U);
                }
            }
        }
    }

    return crc;
}
