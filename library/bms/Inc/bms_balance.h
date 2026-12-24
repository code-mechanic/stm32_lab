/**
 * @file    bms_balance.h
 * @brief   Passive cell balancing with BQ76925 non-adjacent FET constraint.
 */

#ifndef LIB_BMS_BALANCE_H
#define LIB_BMS_BALANCE_H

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
 * @brief Runtime state for odd/even alternating passive balancing.
 */
typedef struct
{
    uint32_t phase_elapsed_ms; /**< Time spent in current odd/even phase (ms) */
    bool     odd_phase;        /**< false = even cells (0,2,4), true = odd cells (1,3,5) */
    uint8_t  active_mask;      /**< Last computed balancing bitmask */
} bms_balance_t;

// +--------------------------------------------------------------------------+
// |                          Public Functions Prototypes                     |
// +--------------------------------------------------------------------------+

/**
 * @brief Initialize passive cell balancing state.
 *
 * @param p_bal Pointer to balancing context.
 */
void bms_balance_init(bms_balance_t *p_bal);

/**
 * @brief Compute a BQ76925-safe (non-adjacent) passive balancing bitmask.
 *
 * @param p_bal       Pointer to balancing context.
 * @param p_cfg       Pointer to pack configuration.
 * @param p_meas      Pointer to latest raw measurements.
 * @param cell_min_mv Lowest active cell voltage (mV).
 * @param cell_max_mv Highest active cell voltage (mV).
 * @param fault_mask  Current active BMS fault bitmask.
 * @param dt_ms       Elapsed time since previous step (ms).
 * @return Bitmask where bit n = 1 enables balancing on cell n.
 */
uint8_t bms_balance_step(bms_balance_t *p_bal,
                         const bms_config_t *p_cfg,
                         const bms_meas_t *p_meas,
                         uint16_t cell_min_mv,
                         uint16_t cell_max_mv,
                         uint32_t fault_mask,
                         uint32_t dt_ms);

#ifdef __cplusplus
}
#endif

#endif // LIB_BMS_BALANCE_H
