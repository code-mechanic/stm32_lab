/**
 * @file    bms_config.h
 * @brief   User-configurable pack, protection, hardware, and timing settings.
 *
 * This is the primary file to edit when adapting the firmware to a different
 * battery pack, shunt resistor, AFE backend, or protection policy.
 *
 * Baseline profile matches docs/app_bms/bms_12v_spec.md:
 *   4S1P LiFePO4 (12.8 V nominal, 10.0-14.6 V), 3.2 Ah, 2 A chg / 5 A dsg.
 */

#ifndef BMS_CONFIG_H
#define BMS_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

// +--------------------------------------------------------------------------+
// |                         Public Definitions and Macros                    |
// +--------------------------------------------------------------------------+

/* --------------------------------------------------------------------------
 * AFE Backend Selection
 * -------------------------------------------------------------------------- */

/**
 * @brief Selects the Analog Front End (AFE) backend at compile time.
 *
 * - 1U: Use mock backend (application/bms/Src/afe_mock.c) returning simulated
 *       resting 4S LiFePO4 readings. Use for Nucleo-G474RE bring-up without PCB.
 * - 0U: Use real TI BQ76925 I2C + ADC driver (planned in SW2/SW3).
 */
#define BMS_CFG_USE_MOCK_AFE            (1U)

/* --------------------------------------------------------------------------
 * Pack Topology & Capacity
 * -------------------------------------------------------------------------- */

/**
 * @brief Number of battery cells connected in series.
 *
 * Units: cells. Valid range: 1U..BMS_MAX_SERIES_CELLS (6U).
 * TI BQ76925 supports 3S..6S. Set to 4U for a 12.8 V nominal LiFePO4 pack.
 * Update afe_mock.c / hardware wiring to match if you change this value.
 */
#define BMS_CFG_SERIES_CELLS            (4U)

/**
 * @brief Nominal total pack capacity used for Coulomb counting SoC estimation.
 *
 * Units: mAh. Example values:
 *   - 3200U for 4S1P 26650 LiFePO4 (3.2 Ah, default demo pack)
 *   - 6000U for 4S1P 32700 LiFePO4 (6.0 Ah)
 * Multiply single-cell capacity by parallel count P when building xSyP packs.
 */
#define BMS_CFG_NOMINAL_CAPACITY_MAH    (3200U)

/* --------------------------------------------------------------------------
 * Current-Sense Shunt & Hardware Short-Circuit Threshold
 * -------------------------------------------------------------------------- */

/**
 * @brief Low-side current-sense shunt resistance.
 *
 * Units: milliohms (mOhm). Default: 10U (0.010 Ohm, 3 W metal-strip resistor).
 * Power dissipation check: P = I^2 * R (5 A -> 0.25 W; 12.5 A SC -> 1.56 W peak).
 * Paired with BQ76925 REF_SEL = 1 (VREF = 3.0 V) and I_GAIN = 1 (8x gain),
 * 10 mOhm yields 80 mV/A sensitivity on VIOUT (6.25 A chg / 18.75 A dsg max).
 * Update this whenever the physical shunt resistor value is changed.
 */
#define BMS_CFG_SHUNT_MOHM              (10U)

/**
 * @brief Hardware short-circuit (SC) comparator trip current magnitude.
 *
 * Units: mA (positive magnitude). Default: 12500 (12.5 A).
 * Must align with a BQ76925 VITRIP step (25 mV..400 mV in 25 mV increments):
 *   V_trip = (BMS_CFG_SC_TRIP_MA / 1000) * (BMS_CFG_SHUNT_MOHM / 1000)
 * With 10 mOhm, 12500 mA produces exactly 125 mV (supported VITRIP step).
 * Trips the ALERT pin in ~100 us to latch the discharge FET OFF.
 */
#define BMS_CFG_SC_TRIP_MA              (12500)

/* --------------------------------------------------------------------------
 * Cell Voltage Protection Thresholds (LiFePO4 Baseline)
 * -------------------------------------------------------------------------- */

/**
 * @brief Per-cell Over-Voltage (OV) fault trip threshold.
 *
 * Units: mV. Default: 3650U (3.65 V, standard LiFePO4 max charge cutoff).
 * Exceeding this value disables the charge (CHG) FET to prevent cell damage.
 * For Li-ion/NMC packs, adjust to cell datasheet (typically 4200U).
 */
#define BMS_CFG_CELL_OV_TRIP_MV         (3650U)

/**
 * @brief Per-cell Over-Voltage (OV) recovery threshold (hysteresis).
 *
 * Units: mV. Default: 3450U (3.45 V, 200 mV hysteresis below OV trip).
 * Must be strictly less than BMS_CFG_CELL_OV_TRIP_MV to prevent chatter.
 */
#define BMS_CFG_CELL_OV_RECOVER_MV      (3450U)

/**
 * @brief Per-cell Under-Voltage (UV) fault trip threshold.
 *
 * Units: mV. Default: 2500U (2.50 V, standard LiFePO4 empty cutoff).
 * Falling below this value disables the discharge (DSG) FET.
 * For Li-ion/NMC packs, adjust to cell datasheet (typically 3000U).
 */
#define BMS_CFG_CELL_UV_TRIP_MV         (2500U)

/**
 * @brief Per-cell Under-Voltage (UV) recovery threshold (hysteresis).
 *
 * Units: mV. Default: 2800U (2.80 V, 300 mV hysteresis above UV trip).
 * Must be strictly greater than BMS_CFG_CELL_UV_TRIP_MV to avoid rapid toggling.
 */
#define BMS_CFG_CELL_UV_RECOVER_MV      (2800U)

/* --------------------------------------------------------------------------
 * Pack Current Protection Thresholds (Software OC)
 * -------------------------------------------------------------------------- */

/**
 * @brief Software Charge Over-Current (OC) trip limit.
 *
 * Units: mA (positive). Default: 3000 (3.0 A).
 * Set above nominal charge current (2.0 A) and within BQ76925 charge headroom
 * (6.25 A at 10 mOhm, I_GAIN = 1). Verify against cell max charge C-rating.
 */
#define BMS_CFG_CHG_OC_TRIP_MA          (3000)

/**
 * @brief Software Discharge Over-Current (OC) trip magnitude.
 *
 * Units: mA (positive magnitude; compared against -current_ma).
 * Default: 8000 (8.0 A). Set above nominal load (5.0 A) and below hardware SC
 * threshold (BMS_CFG_SC_TRIP_MA = 12.5 A).
 */
#define BMS_CFG_DSG_OC_TRIP_MA          (8000)

/* --------------------------------------------------------------------------
 * Pack Temperature Protection Thresholds
 * -------------------------------------------------------------------------- */

/**
 * @brief Charge Over-Temperature (OT) trip threshold.
 *
 * Units: 0.1 degC (signed). Default: 450 (+45.0 degC).
 * Most LiFePO4 cells specify a stricter max temperature during charging than
 * discharging. Exceeding this disables the CHG FET.
 */
#define BMS_CFG_CHG_OT_TRIP_DECI_C      (450)

/**
 * @brief Discharge Over-Temperature (OT) trip threshold.
 *
 * Units: 0.1 degC (signed). Default: 600 (+60.0 degC).
 * Exceeding this disables both CHG and DSG FETs for thermal safety.
 */
#define BMS_CFG_DSG_OT_TRIP_DECI_C      (600)

/**
 * @brief Charge Under-Temperature (UT) trip threshold.
 *
 * Units: 0.1 degC (signed). Default: 0 (0.0 degC).
 * Charging LiFePO4 below 0 degC causes lithium plating and permanent damage;
 * falling to or below this threshold disables the CHG FET.
 */
#define BMS_CFG_CHG_UT_TRIP_DECI_C      (0)

/**
 * @brief Discharge Under-Temperature (UT) trip threshold.
 *
 * Units: 0.1 degC (signed). Default: -100 (-10.0 degC).
 * Adjust per exact cell datasheet (some LFP cells allow down to -20 degC).
 */
#define BMS_CFG_DSG_UT_TRIP_DECI_C      (-100)

/* --------------------------------------------------------------------------
 * Passive Cell Balancing Parameters
 * -------------------------------------------------------------------------- */

/**
 * @brief Minimum cell voltage required to allow passive cell balancing.
 *
 * Units: mV. Default: 3400U (3.40 V, upper knee of the LiFePO4 curve).
 * Avoid balancing on the flat mid-SoC plateau (~3.25-3.35 V), where voltage
 * differences do not reliably indicate SoC imbalance.
 */
#define BMS_CFG_BALANCE_START_MV        (3400U)

/**
 * @brief Minimum voltage spread (cell_v - cell_min_v) to bleed a cell.
 *
 * Units: mV. Default: 25U (25 mV).
 * Too small causes unnecessary heat/churn from ADC noise; too large leaves
 * usable capacity stranded at top of charge.
 */
#define BMS_CFG_BALANCE_DELTA_MV        (25U)

/* --------------------------------------------------------------------------
 * Cooperative Scheduler Timing
 * -------------------------------------------------------------------------- */

/**
 * @brief Period between bms_core_step() monitoring/control executions.
 *
 * Units: milliseconds (ms). Default: 100U (10 Hz full scan rate).
 * Lower values improve software fault reaction time but increase I2C/ADC load.
 */
#define BMS_CFG_STEP_PERIOD_MS          (100U)

/**
 * @brief Period between UART telemetry prints and heartbeat LED toggles.
 *
 * Units: milliseconds (ms). Default: 1000U (1 Hz human-readable serial output).
 * Reduce (e.g., 200U) only if capturing high-rate CSV logs; ensure UART baud
 * rate can drain the full frame within one period.
 */
#define BMS_CFG_LOG_PERIOD_MS           (1000U)

#ifdef __cplusplus
}
#endif

#endif // BMS_CONFIG_H
