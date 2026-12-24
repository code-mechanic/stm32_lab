/**
 * @file    bsp_i2c.h
 * @brief   STM32G474RE I2C1 BSP driver with bounded timeouts & bus recovery.
 *
 * Uses raw 7-bit-address transmit/receive primitives so TI BQ76925's combined
 * (I2C_GROUP_ADDR << 3) | REG_ADDR addressing works directly.
 */

#ifndef BSP_I2C_H
#define BSP_I2C_H

#ifdef __cplusplus
extern "C" {
#endif

// +--------------------------------------------------------------------------+
// |                                  Includes                                |
// +--------------------------------------------------------------------------+

#include "bms_types.h"
#include "stm32g4xx_hal.h"

// +--------------------------------------------------------------------------+
// |                             Externed variables                           |
// +--------------------------------------------------------------------------+

extern I2C_HandleTypeDef g_bsp_i2c_handle;

// +--------------------------------------------------------------------------+
// |                          Public Functions Prototypes                     |
// +--------------------------------------------------------------------------+

/** @brief Initialize I2C1 at 100 kHz standard mode. */
bms_status_t bsp_i2c_init(void);

/** @brief Check whether a 7-bit I2C slave address ACKs on the bus. */
bms_status_t bsp_i2c_probe(uint8_t addr_7bit, uint32_t timeout_ms);

/** @brief Transmit raw bytes to a 7-bit I2C slave address. */
bms_status_t bsp_i2c_write_raw(uint8_t addr_7bit,
                               const uint8_t *p_data,
                               uint16_t len,
                               uint32_t timeout_ms);

/** @brief Receive raw bytes from a 7-bit I2C slave address. */
bms_status_t bsp_i2c_read_raw(uint8_t addr_7bit,
                              uint8_t *p_data,
                              uint16_t len,
                              uint32_t timeout_ms);

/** @brief Recover stuck SDA line using 9 SCL clock pulses and re-init I2C1. */
bms_status_t bsp_i2c_bus_recover(void);

#ifdef __cplusplus
}
#endif

#endif // BSP_I2C_H
