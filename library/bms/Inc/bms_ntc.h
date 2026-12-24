/**
 * @file    bms_ntc.h
 * @brief   Fixed-point 103AT-11 NTC thermistor conversion (no float/libc).
 */

#ifndef LIB_BMS_NTC_H
#define LIB_BMS_NTC_H

#ifdef __cplusplus
extern "C" {
#endif

// +--------------------------------------------------------------------------+
// |                                  Includes                                |
// +--------------------------------------------------------------------------+

#include "bms_types.h"

// +--------------------------------------------------------------------------+
// |                          Public Functions Prototypes                     |
// +--------------------------------------------------------------------------+

/**
 * @brief Convert NTC divider voltage to temperature using piecewise LUT.
 *
 * Matches the HW1 divider:
 *   VTB (RTB = 90 Ohm typ) -> R_pu (10 kOhm) -> ADC node -> 103AT-11 NTC -> GND
 *
 * @param v_ntc_mv Measured ADC node voltage in mV.
 * @param vref_mv  Divider excitation voltage (V3P3 / VTB) in mV (must be > 0).
 * @param p_out    Output temperature in 0.1 degC units (e.g., 250 = 25.0 C).
 * @return BMS_OK on success, BMS_ERR_PARAM on invalid input.
 */
bms_status_t bms_ntc_mv_to_deci_c(uint16_t v_ntc_mv,
                                  uint16_t vref_mv,
                                  int16_t *p_out);

#ifdef __cplusplus
}
#endif

#endif // LIB_BMS_NTC_H
