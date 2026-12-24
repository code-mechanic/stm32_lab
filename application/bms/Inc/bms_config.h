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
 * - Units:      enum/flag (0U or 1U)
 * - Default:    1U (mock backend)
 * - Option 1U:  Use application/bms/Src/afe_mock.c (simulated 4S LiFePO4).
 * - Option 0U:  Use real TI BQ76925 I2C + ADC driver (planned in SW2/SW3).
 * - Edit when:  Switching from Nucleo-G474RE mock bring-up to real hardware.
 */
#define BMS_CFG_USE_MOCK_AFE            (1U)

/* --------------------------------------------------------------------------
 * Pack Topology & Capacity
 * -------------------------------------------------------------------------- */

/**
 * @brief Number of battery cells connected in series.
 *
 * - Units:      cells
 * - Default:    4U (12.8 V nominal LiFePO4 pack)
 * - Range:      1U..BMS_MAX_SERIES_CELLS (6U)
 * - HW limit:   TI BQ76925 supports 3S..6S.
 * - Edit when:  Changing series cell count (also update afe_mock.c / wiring).
 */
#define BMS_CFG_SERIES_CELLS            (4U)

/**
 * @brief Nominal total pack capacity used for Coulomb counting SoC estimation.
 *
 * - Units:      mAh
 * - Default:    3200U (4S1P 26650 LiFePO4, 3.2 Ah)
 * - Example:    6000U for 4S1P 32700 LiFePO4 (6.0 Ah)
 * - Formula:    single_cell_capacity_mah * parallel_count_P
 * - Edit when:  Using different cell capacity or parallel cell count (xSyP).
 */
#define BMS_CFG_NOMINAL_CAPACITY_MAH    (3200U)

/* --------------------------------------------------------------------------
 * Current-Sense Shunt & Hardware Short-Circuit Threshold
 * -------------------------------------------------------------------------- */

/**
 * @brief Low-side current-sense shunt resistance.
 *
 * - Units:      milliohms (mOhm)
 * - Default:    10U (0.010 Ohm, 3 W metal-strip resistor)
 * - Power:      P = I^2 * R (5 A -> 0.25 W; 12.5 A SC -> 1.56 W peak)
 * - Scaling:    With BQ76925 REF_SEL=1 (3.0 V) and I_GAIN=1 (8x), yields
 *               80 mV/A on VIOUT (6.25 A chg / 18.75 A dsg max range).
 * - Edit when:  Changing the physical current-sense shunt resistor value.
 */
#define BMS_CFG_SHUNT_MOHM              (10U)

/**
 * @brief Hardware short-circuit (SC) comparator trip current magnitude.
 *
 * - Units:      mA (positive magnitude)
 * - Default:    12500 (12.5 A)
 * - Constraint: Must match a BQ76925 VITRIP step (25..400 mV in 25 mV steps).
 * - Formula:    V_trip_mv = (BMS_CFG_SC_TRIP_MA * BMS_CFG_SHUNT_MOHM) / 1000
 * - Check:      12500 mA * 10 mOhm = 125 mV (valid VITRIP step).
 * - Action:     Asserts ALERT in ~100 us to latch DSG FET OFF.
 * - Edit when:  Changing shunt value or desired short-circuit cutoff current.
 */
#define BMS_CFG_SC_TRIP_MA              (12500)

/* --------------------------------------------------------------------------
 * Cell Voltage Protection Thresholds (LiFePO4 Baseline)
 * -------------------------------------------------------------------------- */

/**
 * @brief Per-cell Over-Voltage (OV) fault trip threshold.
 *
 * - Units:      mV
 * - Default:    3650U (3.65 V, standard LiFePO4 max charge cutoff)
 * - Action:     Disables charge (CHG) FET to prevent overcharging damage.
 * - Note:       For Li-ion/NMC packs, typically 4200U.
 * - Edit when:  Changing cell chemistry or matching exact cell datasheet.
 */
#define BMS_CFG_CELL_OV_TRIP_MV         (3650U)

/**
 * @brief Per-cell Over-Voltage (OV) recovery threshold (hysteresis).
 *
 * - Units:      mV
 * - Default:    3450U (3.45 V, 200 mV hysteresis below OV trip)
 * - Constraint: Must be strictly less than BMS_CFG_CELL_OV_TRIP_MV.
 * - Action:     Permits re-enabling CHG FET once all cells drop below limit.
 * - Edit when:  Adjusting OV hysteresis or changing cell chemistry.
 */
#define BMS_CFG_CELL_OV_RECOVER_MV      (3450U)

/**
 * @brief Per-cell Under-Voltage (UV) fault trip threshold.
 *
 * - Units:      mV
 * - Default:    2500U (2.50 V, standard LiFePO4 empty cutoff)
 * - Action:     Disables discharge (DSG) FET to prevent deep-discharge damage.
 * - Note:       For Li-ion/NMC packs, typically 3000U.
 * - Edit when:  Changing cell chemistry or matching exact cell datasheet.
 */
#define BMS_CFG_CELL_UV_TRIP_MV         (2500U)

/**
 * @brief Per-cell Under-Voltage (UV) recovery threshold (hysteresis).
 *
 * - Units:      mV
 * - Default:    2800U (2.80 V, 300 mV hysteresis above UV trip)
 * - Constraint: Must be strictly greater than BMS_CFG_CELL_UV_TRIP_MV.
 * - Action:     Permits re-enabling DSG FET once all cells rise above limit.
 * - Edit when:  Adjusting UV hysteresis or changing cell chemistry.
 */
#define BMS_CFG_CELL_UV_RECOVER_MV      (2800U)

/* --------------------------------------------------------------------------
 * Pack Current Protection Thresholds (Software OC)
 * -------------------------------------------------------------------------- */

/**
 * @brief Software Charge Over-Current (OC) trip limit.
 *
 * - Units:      mA (positive)
 * - Default:    3000 (3.0 A)
 * - Baseline:   Above 2.0 A nominal charge current.
 * - Constraint: Must stay within BQ76925 charge headroom (6.25 A @ 10 mOhm, 8x).
 * - Action:     Disables CHG FET after software debounce delay.
 * - Edit when:  Matching charger rating or cell max charge C-rate.
 */
#define BMS_CFG_CHG_OC_TRIP_MA          (3000)

/**
 * @brief Software Charge Over-Current (OC) recovery threshold.
 *
 * - Units:      mA (positive)
 * - Default:    2000 (2.0 A)
 * - Constraint: Must be strictly less than BMS_CFG_CHG_OC_TRIP_MA.
 * - Action:     Permits clearing CHG OC fault after debounce period.
 * - Edit when:  Tuning charge OC hysteresis.
 */
#define BMS_CFG_CHG_OC_RECOVER_MA       (2000)

/**
 * @brief Software Discharge Over-Current (OC) trip magnitude.
 *
 * - Units:      mA (positive magnitude; compared against -current_ma)
 * - Default:    8000 (8.0 A)
 * - Baseline:   Above 5.0 A nominal load current.
 * - Constraint: Must stay below BMS_CFG_SC_TRIP_MA (12500 mA).
 * - Action:     Disables DSG FET after software debounce delay.
 * - Edit when:  Matching load rating or cell max discharge C-rate.
 */
#define BMS_CFG_DSG_OC_TRIP_MA          (8000)

/**
 * @brief Software Discharge Over-Current (OC) recovery magnitude.
 *
 * - Units:      mA (positive magnitude; compared against -current_ma)
 * - Default:    5000 (5.0 A)
 * - Constraint: Must be strictly less than BMS_CFG_DSG_OC_TRIP_MA.
 * - Action:     Permits clearing DSG OC fault after debounce period.
 * - Edit when:  Tuning discharge OC hysteresis.
 */
#define BMS_CFG_DSG_OC_RECOVER_MA       (5000)

/* --------------------------------------------------------------------------
 * Protection Debounce Timers
 * -------------------------------------------------------------------------- */

/**
 * @brief Debounce time for cell OV and UV trip/recovery.
 *
 * - Units:      milliseconds (ms)
 * - Default:    1000U (1.0 s)
 * - Note:       Filters brief load-step voltage sag or charger spikes.
 * - Edit when:  Tuning voltage fault responsiveness.
 */
#define BMS_CFG_VOLT_DEBOUNCE_MS        (1000U)

/**
 * @brief Debounce time for software charge/discharge OC trip/recovery.
 *
 * - Units:      milliseconds (ms)
 * - Default:    500U (0.5 s)
 * - Note:       Allows short capacitive inrush; SC bypasses this timer.
 * - Edit when:  Matching load inrush profile.
 */
#define BMS_CFG_CURR_DEBOUNCE_MS        (500U)

/**
 * @brief Debounce time for OT and UT trip/recovery.
 *
 * - Units:      milliseconds (ms)
 * - Default:    2000U (2.0 s)
 * - Note:       Temperature changes slowly; filters ADC/EMI glitches.
 * - Edit when:  Tuning thermal fault filtering.
 */
#define BMS_CFG_TEMP_DEBOUNCE_MS        (2000U)

/* --------------------------------------------------------------------------
 * Pack Temperature Protection Thresholds
 * -------------------------------------------------------------------------- */

/**
 * @brief Charge Over-Temperature (OT) trip threshold.
 *
 * - Units:      0.1 degC (signed)
 * - Default:    450 (+45.0 degC)
 * - Note:       Charging typically has a stricter thermal limit than discharging.
 * - Action:     Disables CHG FET.
 * - Edit when:  Matching exact cell datasheet charge temperature limit.
 */
#define BMS_CFG_CHG_OT_TRIP_DECI_C      (450)

/**
 * @brief Discharge Over-Temperature (OT) trip threshold.
 *
 * - Units:      0.1 degC (signed)
 * - Default:    600 (+60.0 degC)
 * - Action:     Disables both CHG and DSG FETs for thermal safety.
 * - Edit when:  Matching exact cell datasheet discharge temperature limit.
 */
#define BMS_CFG_DSG_OT_TRIP_DECI_C      (600)

/**
 * @brief Charge Under-Temperature (UT) trip threshold.
 *
 * - Units:      0.1 degC (signed)
 * - Default:    0 (0.0 degC)
 * - Note:       Charging LiFePO4 below 0 degC risks permanent lithium plating.
 * - Action:     Disables CHG FET.
 * - Edit when:  Using low-temperature-rated cells with a different spec.
 */
#define BMS_CFG_CHG_UT_TRIP_DECI_C      (0)

/**
 * @brief Discharge Under-Temperature (UT) trip threshold.
 *
 * - Units:      0.1 degC (signed)
 * - Default:    -100 (-10.0 degC)
 * - Note:       Some LiFePO4 cells permit discharging down to -20 degC (-200).
 * - Action:     Disables DSG FET.
 * - Edit when:  Matching exact cell datasheet low-temperature discharge rating.
 */
#define BMS_CFG_DSG_UT_TRIP_DECI_C      (-100)

/**
 * @brief Temperature recovery hysteresis applied to all OT/UT thresholds.
 *
 * - Units:      0.1 degC (positive)
 * - Default:    50 (5.0 degC)
 * - Example:    CHG OT trips at 45.0 degC and recovers at 40.0 degC.
 * - Edit when:  Adjusting thermal fault recovery margin.
 */
#define BMS_CFG_TEMP_HYST_DECI_C        (50)

/* --------------------------------------------------------------------------
 * Passive Cell Balancing Parameters
 * -------------------------------------------------------------------------- */

/**
 * @brief Minimum cell voltage required to allow passive cell balancing.
 *
 * - Units:      mV
 * - Default:    3400U (3.40 V, upper knee of the LiFePO4 curve)
 * - Note:       Avoid balancing on the flat mid-SoC plateau (~3.25-3.35 V).
 * - Edit when:  Changing chemistry (e.g., ~4000U for Li-ion/NMC).
 */
#define BMS_CFG_BALANCE_START_MV        (3400U)

/**
 * @brief Minimum voltage spread (cell_v - cell_min_v) to bleed a cell.
 *
 * - Units:      mV
 * - Default:    25U (25 mV)
 * - Trade-off:  Too small wastes heat on ADC noise; too large leaves mismatch.
 * - Edit when:  Tuning balancing aggressiveness or ADC noise margin.
 */
#define BMS_CFG_BALANCE_DELTA_MV        (25U)

/**
 * @brief Maximum discharge current at which balancing is still permitted.
 *
 * - Units:      mA (negative = discharge direction)
 * - Default:    -200 (-0.2 A)
 * - Note:       Allows balancing during charging or light idle/rest only.
 * - Edit when:  Changing idle current threshold for balancing.
 */
#define BMS_CFG_BALANCE_MAX_DSG_MA      (-200)

/**
 * @brief Alternation period between even and odd balancing phases.
 *
 * - Units:      milliseconds (ms)
 * - Default:    1000U (1.0 s per phase)
 * - HW rule:    BQ76925 blocks simultaneous adjacent cell balancing FETs.
 * - Edit when:  Tuning thermal spread / alternation cadence during balancing.
 */
#define BMS_CFG_BALANCE_PHASE_MS        (1000U)

/* --------------------------------------------------------------------------
 * State of Charge (SoC) Estimation
 * -------------------------------------------------------------------------- */

/**
 * @brief Zero-current deadband for Coulomb counting drift suppression.
 *
 * - Units:      mA (magnitude around 0 mA)
 * - Default:    20 (0.02 A, ~2 LSB on 12-bit ADC with 10 mOhm, 8x gain)
 * - Note:       Currents with |I| <= deadband are ignored in integration.
 * - Edit when:  Adjusting after measuring real shunt/ADC offset noise.
 */
#define BMS_CFG_SOC_ZERO_DEADBAND_MA    (20)

/* --------------------------------------------------------------------------
 * Cooperative Scheduler Timing
 * -------------------------------------------------------------------------- */

/**
 * @brief Period between bms_core_step() monitoring/control executions.
 *
 * - Units:      milliseconds (ms)
 * - Default:    100U (10 Hz full scan rate)
 * - Trade-off:  Smaller values react faster but increase I2C/ADC bus load.
 * - Edit when:  Tuning software fault response time or CPU/bus utilization.
 */
#define BMS_CFG_STEP_PERIOD_MS          (100U)

/**
 * @brief Period between UART telemetry prints and heartbeat LED toggles.
 *
 * - Units:      milliseconds (ms)
 * - Default:    1000U (1 Hz human-readable serial output)
 * - Note:       Ensure UART baud rate drains each frame within one period.
 * - Edit when:  Adjusting serial log rate (e.g., 200U for faster plotting).
 */
#define BMS_CFG_LOG_PERIOD_MS           (1000U)

#ifdef __cplusplus
}
#endif

#endif // BMS_CONFIG_H
