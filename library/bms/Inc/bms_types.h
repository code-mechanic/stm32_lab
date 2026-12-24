/**
 * @file    bms_types.h
 * @brief   Core freestanding types for the BMS library (zero HAL/libc deps).
 */

#ifndef LIB_BMS_TYPES_H
#define LIB_BMS_TYPES_H

#ifdef __cplusplus
extern "C" {
#endif

// +--------------------------------------------------------------------------+
// |                                  Includes                                |
// +--------------------------------------------------------------------------+

#include <stdbool.h>
#include <stdint.h>

// +--------------------------------------------------------------------------+
// |                         Public Definitions and Macros                    |
// +--------------------------------------------------------------------------+

/** @brief Maximum number of series cells supported by the BMS core (BQ76925 supports 3S-6S). */
#define BMS_MAX_SERIES_CELLS        (6U)

/**
 * @brief Fault bitmask flags reported in bms_telemetry_t::fault_mask.
 *
 * Multiple faults may be asserted simultaneously. Bits are cleared only after
 * the corresponding recovery condition and debounce period are satisfied
 * (latched faults require explicit reset or load-removal qualification).
 */
/** No active faults; normal operation permitted. */
#define BMS_FAULT_NONE              (0UL)
/** Cell Over-Voltage: any cell >= cell_ov_trip_mv. Action: disable CHG FET. */
#define BMS_FAULT_CELL_OV           (1UL << 0)
/** Cell Under-Voltage: any cell <= cell_uv_trip_mv. Action: disable DSG FET. */
#define BMS_FAULT_CELL_UV           (1UL << 1)
/** Charge Over-Current: pack current >= chg_oc_trip_ma. Action: disable CHG FET. */
#define BMS_FAULT_CHG_OC            (1UL << 2)
/** Discharge Over-Current: pack current <= -dsg_oc_trip_ma. Action: disable DSG FET. */
#define BMS_FAULT_DSG_OC            (1UL << 3)
/** Short-Circuit: AFE hardware OC/SC comparator asserted (ALERT). Action: latch DSG FET OFF. */
#define BMS_FAULT_SHORT_CIRCUIT     (1UL << 4)
/** Charge Over-Temperature: pack temp >= chg_ot_trip_deci_c. Action: disable CHG FET. */
#define BMS_FAULT_CHG_OT            (1UL << 5)
/** Discharge Over-Temperature: pack temp >= dsg_ot_trip_deci_c. Action: disable CHG & DSG FETs. */
#define BMS_FAULT_DSG_OT            (1UL << 6)
/** Charge Under-Temperature: pack temp <= chg_ut_trip_deci_c (lithium plating risk). Action: disable CHG FET. */
#define BMS_FAULT_CHG_UT            (1UL << 7)
/** Discharge Under-Temperature: pack temp <= dsg_ut_trip_deci_c. Action: disable DSG FET. */
#define BMS_FAULT_DSG_UT            (1UL << 8)
/** Open-Wire: disconnected cell voltage sense line detected. Action: disable CHG & DSG FETs. */
#define BMS_FAULT_OPEN_WIRE         (1UL << 9)
/** AFE Communication Error: I2C/backend init or read failure. Action: fail-safe FETs OFF. */
#define BMS_FAULT_AFE_COMM          (1UL << 10)

// +--------------------------------------------------------------------------+
// |                             Public Typedef enums                         |
// +--------------------------------------------------------------------------+

/**
 * @brief Generic BMS library status codes.
 */
typedef enum
{
    BMS_OK          = 0,    /**< Operation completed successfully */
    BMS_ERR_PARAM   = -1,   /**< Invalid pointer or out-of-range configuration */
    BMS_ERR_IO      = -2,   /**< AFE communication or measurement acquisition error */
    BMS_ERR_STATE   = -3    /**< Function called in an invalid BMS lifecycle state */
} bms_status_t;

/**
 * @brief Top-level BMS operational state machine states.
 */
typedef enum
{
    BMS_STATE_INIT     = 0, /**< Startup self-check; FETs held OFF until first valid scan */
    BMS_STATE_NORMAL   = 1, /**< Active monitoring with no blocking faults */
    BMS_STATE_FAULT    = 2, /**< One or more protection faults active; FETs restricted/OFF */
    BMS_STATE_SLEEP    = 3  /**< Low-power idle state awaiting wake event */
} bms_state_t;

// +--------------------------------------------------------------------------+
// |                            Public Typedef structs                        |
// +--------------------------------------------------------------------------+

/**
 * @brief Snapshot of raw measurements returned by an AFE backend.
 */
typedef struct
{
    uint16_t cell_mv[BMS_MAX_SERIES_CELLS]; /**< Individual cell voltages in mV */
    uint8_t  cell_count;                    /**< Number of valid entries in cell_mv */
    int32_t  current_ma;                    /**< Pack current in mA (+charge, -discharge) */
    int16_t  temp_deci_c;                   /**< Pack temperature in 0.1 degC (e.g., 250 = 25.0 C) */
    bool     open_wire_detected;            /**< True if AFE reports open sense line */
    bool     hw_sc_alert;                   /**< True if hardware OC/SC comparator asserted */
} bms_meas_t;

/**
 * @brief Derived pack telemetry updated each BMS core step.
 */
typedef struct
{
    bms_state_t state;                      /**< Current BMS state machine state */
    uint32_t    fault_mask;                 /**< Bitmask of active BMS_FAULT_* flags */
    uint32_t    pack_mv;                    /**< Sum of active cell voltages in mV */
    uint16_t    cell_min_mv;                /**< Lowest active cell voltage in mV */
    uint16_t    cell_max_mv;                /**< Highest active cell voltage in mV */
    uint16_t    cell_delta_mv;              /**< cell_max_mv - cell_min_mv in mV */
    int32_t     current_ma;                 /**< Pack current in mA (+charge, -discharge) */
    int16_t     temp_deci_c;                /**< Pack temperature in 0.1 degC */
    uint16_t    soc_deci_pct;               /**< SoC in 0.1% units (0..1000) */
    uint8_t     balance_mask;               /**< Bit n = cell n balancing enabled */
    bool        chg_fet_on;                 /**< True when charge FET is commanded ON */
    bool        dsg_fet_on;                 /**< True when discharge FET is commanded ON */
} bms_telemetry_t;

/**
 * @brief Pack configuration parameters passed into bms_core_init().
 */
typedef struct
{
    uint8_t  series_cells;                  /**< Active series cells (e.g., 4 for 4S) */
    uint32_t nominal_capacity_mah;          /**< Pack nominal capacity in mAh */
    uint16_t cell_ov_trip_mv;               /**< Cell OV trip threshold in mV */
    uint16_t cell_ov_recover_mv;            /**< Cell OV recovery threshold in mV */
    uint16_t cell_uv_trip_mv;               /**< Cell UV trip threshold in mV */
    uint16_t cell_uv_recover_mv;            /**< Cell UV recovery threshold in mV */
    int32_t  chg_oc_trip_ma;                /**< Positive charge over-current limit in mA */
    int32_t  chg_oc_recover_ma;             /**< Charge OC recovery threshold in mA */
    int32_t  dsg_oc_trip_ma;                /**< Positive magnitude discharge OC limit in mA */
    int32_t  dsg_oc_recover_ma;             /**< Positive magnitude discharge OC recovery in mA */
    uint32_t volt_debounce_ms;              /**< OV/UV debounce time in ms */
    uint32_t curr_debounce_ms;              /**< Software OC debounce time in ms */
    uint32_t temp_debounce_ms;              /**< OT/UT debounce time in ms */
    int16_t  chg_ot_trip_deci_c;            /**< Charge OT trip threshold in 0.1 degC */
    int16_t  dsg_ot_trip_deci_c;            /**< Discharge OT trip threshold in 0.1 degC */
    int16_t  chg_ut_trip_deci_c;            /**< Charge UT trip threshold in 0.1 degC */
    int16_t  dsg_ut_trip_deci_c;            /**< Discharge UT trip threshold in 0.1 degC */
    int16_t  temp_hyst_deci_c;              /**< OT/UT recovery hysteresis in 0.1 degC */
    uint16_t balance_start_mv;              /**< Minimum cell voltage to permit balancing (mV) */
    uint16_t balance_delta_mv;              /**< Min cell-to-min spread to trigger balancing (mV) */
    int32_t  balance_max_dsg_ma;            /**< Max discharge current allowing balancing (mA, negative) */
    uint32_t balance_phase_ms;              /**< Odd/even balancing alternation period in ms */
    int32_t  soc_zero_deadband_ma;          /**< Zero-current deadband for Coulomb counter (mA) */
} bms_config_t;

#ifdef __cplusplus
}
#endif

#endif // LIB_BMS_TYPES_H
