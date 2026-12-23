/**
 * @file    bms_core.h
 * @brief   MCU-agnostic BMS core orchestration API.
 */

#ifndef LIB_BMS_CORE_H
#define LIB_BMS_CORE_H

#ifdef __cplusplus
extern "C" {
#endif

// +--------------------------------------------------------------------------+
// |                                  Includes                                |
// +--------------------------------------------------------------------------+

#include "bms_afe_if.h"

// +--------------------------------------------------------------------------+
// |                            Public Typedef structs                        |
// +--------------------------------------------------------------------------+

/**
 * @brief Runtime context for a BMS instance.
 */
typedef struct
{
    bms_config_t        cfg;         /**< Copy of active pack configuration */
    const bms_afe_if_t *p_afe;       /**< Bound AFE backend interface */
    bms_meas_t          last_meas;   /**< Most recent raw measurement snapshot */
    bms_telemetry_t     telemetry;   /**< Most recent derived telemetry snapshot */
    bool                initialized; /**< True after bms_core_init() succeeds */
} bms_core_t;

// +--------------------------------------------------------------------------+
// |                          Public Functions Prototypes                     |
// +--------------------------------------------------------------------------+

/**
 * @brief Initialize BMS core context and underlying AFE backend.
 *
 * Power FETs are forced OFF (fail-safe default) during initialization.
 *
 * @param p_core Pointer to caller-allocated BMS context.
 * @param p_cfg  Pointer to pack configuration parameters.
 * @param p_afe  Pointer to AFE backend interface.
 * @return BMS_OK on success, error code otherwise.
 */
bms_status_t bms_core_init(bms_core_t *p_core,
                           const bms_config_t *p_cfg,
                           const bms_afe_if_t *p_afe);

/**
 * @brief Execute one periodic BMS monitoring/control cycle.
 *
 * @param p_core Initialized BMS context.
 * @param dt_ms  Elapsed time in milliseconds since previous step.
 * @return BMS_OK on success, error code on AFE/parameter failure.
 */
bms_status_t bms_core_step(bms_core_t *p_core, uint32_t dt_ms);

/**
 * @brief Read-only accessor for the latest derived pack telemetry.
 *
 * @param p_core Initialized BMS context.
 * @return Pointer to telemetry struct, or NULL if @p p_core is NULL.
 */
const bms_telemetry_t *bms_core_get_telemetry(const bms_core_t *p_core);

#ifdef __cplusplus
}
#endif

#endif // LIB_BMS_CORE_H
