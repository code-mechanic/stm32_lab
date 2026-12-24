/**
 * @file    bms_soc.h
 * @brief   Fixed-point LiFePO4 SoC estimator (OCV init + Coulomb counting).
 */

#ifndef LIB_BMS_SOC_H
#define LIB_BMS_SOC_H

#ifdef __cplusplus
extern "C" {
#endif

// +--------------------------------------------------------------------------+
// |                                  Includes                                |
// +--------------------------------------------------------------------------+

#include "bms_types.h"

// +--------------------------------------------------------------------------+
// |                            Public Typedef structs                        |
// +--------------------------------------------------------------------------+

/**
 * @brief Runtime state for integer-exact Coulomb counting.
 *
 * Charge is tracked in milliamp-milliseconds (mA*ms) so 1 mAh = 3,600,000 mA*ms.
 * Using int64_t avoids floating-point rounding drift and libc dependencies.
 */
typedef struct
{
    int64_t  remaining_ma_ms; /**< Remaining charge accumulator (mA*ms) */
    int64_t  capacity_ma_ms;  /**< Full pack nominal charge (mA*ms) */
    int32_t  zero_deadband_ma;/**< Deadband around 0 mA to suppress drift */
    uint16_t soc_deci_pct;    /**< Current SoC in 0.1% units (0..1000) */
    bool     initialized;     /**< True after bms_soc_init_from_ocv() */
} bms_soc_t;

// +--------------------------------------------------------------------------+
// |                          Public Functions Prototypes                     |
// +--------------------------------------------------------------------------+

/**
 * @brief Reset SoC estimator with nominal pack capacity and current deadband.
 *
 * @param p_soc            Pointer to SoC context.
 * @param capacity_mah     Pack nominal capacity in mAh.
 * @param zero_deadband_ma Current magnitude below which integration is skipped (mA).
 * @return BMS_OK on success, BMS_ERR_PARAM on invalid input.
 */
bms_status_t bms_soc_init(bms_soc_t *p_soc,
                          uint32_t capacity_mah,
                          int32_t zero_deadband_ma);

/**
 * @brief Seed SoC from resting LiFePO4 cell OCV using piecewise lookup table.
 *
 * @param p_soc       Pointer to SoC context.
 * @param cell_avg_mv Average resting cell voltage (mV).
 * @return Initialized SoC in 0.1% units (0..1000).
 */
uint16_t bms_soc_init_from_ocv(bms_soc_t *p_soc, uint16_t cell_avg_mv);

/**
 * @brief Update SoC using Coulomb counting and optional OV/UV anchoring.
 *
 * @param p_soc      Pointer to SoC context.
 * @param current_ma Pack current in mA (+charge, -discharge).
 * @param dt_ms      Elapsed time in ms since previous update.
 * @param anchor_100 True to clamp/reset SoC to 100.0% (e.g., cell OV).
 * @param anchor_0   True to clamp/reset SoC to 0.0% (e.g., cell UV).
 * @return Updated SoC in 0.1% units (0..1000).
 */
uint16_t bms_soc_update(bms_soc_t *p_soc,
                        int32_t current_ma,
                        uint32_t dt_ms,
                        bool anchor_100,
                        bool anchor_0);

#ifdef __cplusplus
}
#endif

#endif // LIB_BMS_SOC_H
