/**
 * @file    bms_afe_if.h
 * @brief   Hardware-agnostic Analog Front End (AFE) interface vtable.
 *
 * Allows swapping between a mock backend (early bring-up) and real drivers
 * such as TI BQ76925 without modifying core BMS logic.
 */

#ifndef LIB_BMS_AFE_IF_H
#define LIB_BMS_AFE_IF_H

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

/** @brief AFE backend init callback type. */
typedef bms_status_t (*bms_afe_init_fn)(void *p_ctx);

/** @brief AFE backend measurement read callback type. */
typedef bms_status_t (*bms_afe_read_meas_fn)(void *p_ctx, bms_meas_t *p_out);

/** @brief AFE backend passive cell balancing control callback type. */
typedef bms_status_t (*bms_afe_set_balance_fn)(void *p_ctx, uint8_t mask);

/** @brief AFE backend charge/discharge FET control callback type. */
typedef bms_status_t (*bms_afe_set_fets_fn)(void *p_ctx, bool chg_on, bool dsg_on);

/**
 * @brief Function-pointer interface implemented by each AFE backend.
 */
typedef struct
{
    void                   *p_ctx;             /**< Optional driver-specific context pointer */
    bms_afe_init_fn         init;              /**< Initialize AFE hardware or mock state */
    bms_afe_read_meas_fn    read_measurements; /**< Read cell V, current, temp, and alert flags */
    bms_afe_set_balance_fn  set_balance_mask;  /**< Set passive balancing bitmask (bit n = cell n) */
    bms_afe_set_fets_fn     set_fets;          /**< Command charge and discharge power FETs */
} bms_afe_if_t;

#ifdef __cplusplus
}
#endif

#endif // LIB_BMS_AFE_IF_H
