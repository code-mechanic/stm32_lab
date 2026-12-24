/**
 * @file    bms_protect.h
 * @brief   Pack protection state machine (OV/UV/OC/SC/OT/UT/Open-Wire).
 */

#ifndef LIB_BMS_PROTECT_H
#define LIB_BMS_PROTECT_H

#ifdef __cplusplus
extern "C" {
#endif

// +--------------------------------------------------------------------------+
// |                                  Includes                                |
// +--------------------------------------------------------------------------+

#include "bms_types.h"

// +--------------------------------------------------------------------------+
// |                         Public Definitions and Macros                    |
// +--------------------------------------------------------------------------+

/** @brief Number of debounced software protection channels. */
#define BMS_PROTECT_TIMER_OV        (0U)
#define BMS_PROTECT_TIMER_UV        (1U)
#define BMS_PROTECT_TIMER_CHG_OC    (2U)
#define BMS_PROTECT_TIMER_DSG_OC    (3U)
#define BMS_PROTECT_TIMER_CHG_OT    (4U)
#define BMS_PROTECT_TIMER_DSG_OT    (5U)
#define BMS_PROTECT_TIMER_CHG_UT    (6U)
#define BMS_PROTECT_TIMER_DSG_UT    (7U)
#define BMS_PROTECT_TIMER_COUNT     (8U)

// +--------------------------------------------------------------------------+
// |                            Public Typedef structs                        |
// +--------------------------------------------------------------------------+

/**
 * @brief Runtime state for protection debounce timers and fault flags.
 */
typedef struct
{
    uint32_t fault_mask;                         /**< Active BMS_FAULT_* bitmask */
    uint32_t trip_ms[BMS_PROTECT_TIMER_COUNT];   /**< Elapsed trip-condition time (ms) */
    uint32_t rec_ms[BMS_PROTECT_TIMER_COUNT];    /**< Elapsed recovery-condition time (ms) */
    bool     chg_allowed;                        /**< True if CHG FET may be turned ON */
    bool     dsg_allowed;                        /**< True if DSG FET may be turned ON */
} bms_protect_t;

// +--------------------------------------------------------------------------+
// |                          Public Functions Prototypes                     |
// +--------------------------------------------------------------------------+

/**
 * @brief Reset protection state and debounce timers.
 *
 * @param p_prot Pointer to protection context.
 */
void bms_protect_init(bms_protect_t *p_prot);

/**
 * @brief Evaluate all protection conditions and update FET permissions.
 *
 * @param p_prot      Pointer to protection context.
 * @param p_cfg       Pointer to pack configuration thresholds.
 * @param p_meas      Pointer to latest raw measurements.
 * @param cell_min_mv Lowest active cell voltage (mV).
 * @param cell_max_mv Highest active cell voltage (mV).
 * @param dt_ms       Elapsed time since previous evaluation (ms).
 * @return BMS_OK on success, BMS_ERR_PARAM on NULL pointer.
 */
bms_status_t bms_protect_step(bms_protect_t *p_prot,
                              const bms_config_t *p_cfg,
                              const bms_meas_t *p_meas,
                              uint16_t cell_min_mv,
                              uint16_t cell_max_mv,
                              uint32_t dt_ms);

/**
 * @brief Clear latched hardware short-circuit fault after explicit recovery.
 *
 * @param p_prot Pointer to protection context.
 */
void bms_protect_clear_latched(bms_protect_t *p_prot);

#ifdef __cplusplus
}
#endif

#endif // LIB_BMS_PROTECT_H
