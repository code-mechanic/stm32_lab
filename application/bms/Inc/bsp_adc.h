/**
 * @file    bsp_adc.h
 * @brief   STM32G474RE calibrated 12-bit ADC1 BSP driver with oversampling.
 */

#ifndef BSP_ADC_H
#define BSP_ADC_H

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

extern ADC_HandleTypeDef g_bsp_adc_handle;

// +--------------------------------------------------------------------------+
// |                          Public Functions Prototypes                     |
// +--------------------------------------------------------------------------+

/** @brief Initialize and self-calibrate ADC1 in 12-bit single-ended mode. */
bms_status_t bsp_adc_init(void);

/**
 * @brief Sample an ADC1 channel and average @p samples conversions.
 *
 * @param channel ADC_CHANNEL_* identifier from bms_hw_pins.h.
 * @param samples Number of conversions to average (1..64).
 * @param p_raw   Output averaged 12-bit raw code (0..4095).
 * @return BMS_OK on success, error code on timeout or invalid parameter.
 */
bms_status_t bsp_adc_read_avg(uint32_t channel,
                              uint8_t samples,
                              uint16_t *p_raw);

/**
 * @brief Convert a 12-bit ADC code to millivolts using given VDDA reference.
 *
 * @param raw     12-bit ADC reading (0..4095).
 * @param vdda_mv Reference voltage in mV (typically 3300U).
 * @return Converted voltage in mV.
 */
uint16_t bsp_adc_raw_to_mv(uint16_t raw, uint16_t vdda_mv);

#ifdef __cplusplus
}
#endif

#endif // BSP_ADC_H
