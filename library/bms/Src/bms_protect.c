// +--------------------------------------------------------------------------+
// |                                  Includes                                |
// +--------------------------------------------------------------------------+

#include "bms_protect.h"

#include <stddef.h>

// +--------------------------------------------------------------------------+
// |                          Private Definitions and Macros                  |
// +--------------------------------------------------------------------------+

/** @brief Faults that require disabling the charge (CHG) FET. */
#define BMS_PROTECT_CHG_BLOCK_MASK \
    (BMS_FAULT_CELL_OV | BMS_FAULT_CHG_OC | BMS_FAULT_CHG_OT | \
     BMS_FAULT_DSG_OT | BMS_FAULT_CHG_UT | BMS_FAULT_OPEN_WIRE | \
     BMS_FAULT_AFE_COMM)

/** @brief Faults that require disabling the discharge (DSG) FET. */
#define BMS_PROTECT_DSG_BLOCK_MASK \
    (BMS_FAULT_CELL_UV | BMS_FAULT_DSG_OC | BMS_FAULT_SHORT_CIRCUIT | \
     BMS_FAULT_DSG_OT | BMS_FAULT_DSG_UT | BMS_FAULT_OPEN_WIRE | \
     BMS_FAULT_AFE_COMM)

// +--------------------------------------------------------------------------+
// |                          Private Functions Prototypes                    |
// +--------------------------------------------------------------------------+

static void bms_protect_eval_flag(bms_protect_t *p_prot,
                                  uint8_t timer_idx,
                                  uint32_t fault_bit,
                                  bool trip_cond,
                                  bool rec_cond,
                                  uint32_t debounce_ms,
                                  uint32_t dt_ms);

// +--------------------------------------------------------------------------+
// |                          Public Functions Definitions                    |
// +--------------------------------------------------------------------------+

void bms_protect_init(bms_protect_t *p_prot)
{
    uint8_t idx = 0U;

    if (p_prot != NULL)
    {
        p_prot->fault_mask = BMS_FAULT_NONE;
        p_prot->chg_allowed = false;
        p_prot->dsg_allowed = false;

        for (idx = 0U; idx < BMS_PROTECT_TIMER_COUNT; idx++)
        {
            p_prot->trip_ms[idx] = 0U;
            p_prot->rec_ms[idx] = 0U;
        }
    }
}

bms_status_t bms_protect_step(bms_protect_t *p_prot,
                              const bms_config_t *p_cfg,
                              const bms_meas_t *p_meas,
                              uint16_t cell_min_mv,
                              uint16_t cell_max_mv,
                              uint32_t dt_ms)
{
    bms_status_t status = BMS_OK;

    if ((p_prot == NULL) || (p_cfg == NULL) || (p_meas == NULL))
    {
        status = BMS_ERR_PARAM;
    }
    else
    {
        bool ov_trip = (cell_max_mv >= p_cfg->cell_ov_trip_mv);
        bool ov_rec = (cell_max_mv <= p_cfg->cell_ov_recover_mv);
        bool uv_trip = (cell_min_mv <= p_cfg->cell_uv_trip_mv);
        bool uv_rec = (cell_min_mv >= p_cfg->cell_uv_recover_mv);

        bool chg_oc_trip = (p_meas->current_ma >= p_cfg->chg_oc_trip_ma);
        bool chg_oc_rec = (p_meas->current_ma <= p_cfg->chg_oc_recover_ma);
        bool dsg_oc_trip = (p_meas->current_ma <= (-p_cfg->dsg_oc_trip_ma));
        bool dsg_oc_rec = (p_meas->current_ma >= (-p_cfg->dsg_oc_recover_ma));

        int16_t hyst = p_cfg->temp_hyst_deci_c;
        bool chg_ot_trip = (p_meas->temp_deci_c >= p_cfg->chg_ot_trip_deci_c);
        bool chg_ot_rec = (p_meas->temp_deci_c <= (int16_t)(p_cfg->chg_ot_trip_deci_c - hyst));
        bool dsg_ot_trip = (p_meas->temp_deci_c >= p_cfg->dsg_ot_trip_deci_c);
        bool dsg_ot_rec = (p_meas->temp_deci_c <= (int16_t)(p_cfg->dsg_ot_trip_deci_c - hyst));
        bool chg_ut_trip = (p_meas->temp_deci_c <= p_cfg->chg_ut_trip_deci_c);
        bool chg_ut_rec = (p_meas->temp_deci_c >= (int16_t)(p_cfg->chg_ut_trip_deci_c + hyst));
        bool dsg_ut_trip = (p_meas->temp_deci_c <= p_cfg->dsg_ut_trip_deci_c);
        bool dsg_ut_rec = (p_meas->temp_deci_c >= (int16_t)(p_cfg->dsg_ut_trip_deci_c + hyst));

        /* Hardware short-circuit alert latches immediately (no debounce). */
        if (p_meas->hw_sc_alert != false)
        {
            p_prot->fault_mask |= BMS_FAULT_SHORT_CIRCUIT;
        }

        /* Open-wire condition acts immediately without debounce. */
        if (p_meas->open_wire_detected != false)
        {
            p_prot->fault_mask |= BMS_FAULT_OPEN_WIRE;
        }
        else
        {
            p_prot->fault_mask &= (uint32_t)(~((uint32_t)BMS_FAULT_OPEN_WIRE));
        }

        /* Valid scan clears previous AFE communication error flag. */
        p_prot->fault_mask &= (uint32_t)(~((uint32_t)BMS_FAULT_AFE_COMM));

        /* Debounced voltage, current, and temperature protections. */
        bms_protect_eval_flag(p_prot, BMS_PROTECT_TIMER_OV, BMS_FAULT_CELL_OV,
                              ov_trip, ov_rec, p_cfg->volt_debounce_ms, dt_ms);
        bms_protect_eval_flag(p_prot, BMS_PROTECT_TIMER_UV, BMS_FAULT_CELL_UV,
                              uv_trip, uv_rec, p_cfg->volt_debounce_ms, dt_ms);
        bms_protect_eval_flag(p_prot, BMS_PROTECT_TIMER_CHG_OC, BMS_FAULT_CHG_OC,
                              chg_oc_trip, chg_oc_rec, p_cfg->curr_debounce_ms, dt_ms);
        bms_protect_eval_flag(p_prot, BMS_PROTECT_TIMER_DSG_OC, BMS_FAULT_DSG_OC,
                              dsg_oc_trip, dsg_oc_rec, p_cfg->curr_debounce_ms, dt_ms);
        bms_protect_eval_flag(p_prot, BMS_PROTECT_TIMER_CHG_OT, BMS_FAULT_CHG_OT,
                              chg_ot_trip, chg_ot_rec, p_cfg->temp_debounce_ms, dt_ms);
        bms_protect_eval_flag(p_prot, BMS_PROTECT_TIMER_DSG_OT, BMS_FAULT_DSG_OT,
                              dsg_ot_trip, dsg_ot_rec, p_cfg->temp_debounce_ms, dt_ms);
        bms_protect_eval_flag(p_prot, BMS_PROTECT_TIMER_CHG_UT, BMS_FAULT_CHG_UT,
                              chg_ut_trip, chg_ut_rec, p_cfg->temp_debounce_ms, dt_ms);
        bms_protect_eval_flag(p_prot, BMS_PROTECT_TIMER_DSG_UT, BMS_FAULT_DSG_UT,
                              dsg_ut_trip, dsg_ut_rec, p_cfg->temp_debounce_ms, dt_ms);

        p_prot->chg_allowed = ((p_prot->fault_mask & BMS_PROTECT_CHG_BLOCK_MASK) == 0UL);
        p_prot->dsg_allowed = ((p_prot->fault_mask & BMS_PROTECT_DSG_BLOCK_MASK) == 0UL);
    }

    return status;
}

void bms_protect_clear_latched(bms_protect_t *p_prot)
{
    if (p_prot != NULL)
    {
        p_prot->fault_mask &= (uint32_t)(~((uint32_t)BMS_FAULT_SHORT_CIRCUIT));
    }
}

// +--------------------------------------------------------------------------+
// |                          Private Functions Definitions                   |
// +--------------------------------------------------------------------------+

static void bms_protect_eval_flag(bms_protect_t *p_prot,
                                  uint8_t timer_idx,
                                  uint32_t fault_bit,
                                  bool trip_cond,
                                  bool rec_cond,
                                  uint32_t debounce_ms,
                                  uint32_t dt_ms)
{
    bool is_active = ((p_prot->fault_mask & fault_bit) != 0UL);

    if (is_active == false)
    {
        p_prot->rec_ms[timer_idx] = 0U;
        if (trip_cond != false)
        {
            uint32_t elapsed = p_prot->trip_ms[timer_idx] + dt_ms;
            if (elapsed >= debounce_ms)
            {
                p_prot->fault_mask |= fault_bit;
                p_prot->trip_ms[timer_idx] = 0U;
            }
            else
            {
                p_prot->trip_ms[timer_idx] = elapsed;
            }
        }
        else
        {
            p_prot->trip_ms[timer_idx] = 0U;
        }
    }
    else
    {
        p_prot->trip_ms[timer_idx] = 0U;
        if (rec_cond != false)
        {
            uint32_t elapsed = p_prot->rec_ms[timer_idx] + dt_ms;
            if (elapsed >= debounce_ms)
            {
                p_prot->fault_mask &= (~fault_bit);
                p_prot->rec_ms[timer_idx] = 0U;
            }
            else
            {
                p_prot->rec_ms[timer_idx] = elapsed;
            }
        }
        else
        {
            p_prot->rec_ms[timer_idx] = 0U;
        }
    }
}
