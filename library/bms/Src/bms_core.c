// +--------------------------------------------------------------------------+
// |                                  Includes                                |
// +--------------------------------------------------------------------------+

#include "bms_core.h"

#include <stddef.h>

// +--------------------------------------------------------------------------+
// |                          Private Functions Prototypes                    |
// +--------------------------------------------------------------------------+

static void bms_core_aggregate_cells(bms_core_t *p_core);
static void bms_core_fail_safe_off(bms_core_t *p_core, uint32_t fault_flag);

// +--------------------------------------------------------------------------+
// |                          Public Functions Definitions                    |
// +--------------------------------------------------------------------------+

bms_status_t bms_core_init(bms_core_t *p_core,
                           const bms_config_t *p_cfg,
                           const bms_afe_if_t *p_afe)
{
    bms_status_t status = BMS_OK;

    if ((p_core == NULL) || (p_cfg == NULL) || (p_afe == NULL))
    {
        status = BMS_ERR_PARAM;
    }
    else if ((p_cfg->series_cells == 0U) || (p_cfg->series_cells > BMS_MAX_SERIES_CELLS))
    {
        status = BMS_ERR_PARAM;
    }
    else if ((p_afe->init == NULL) || (p_afe->read_measurements == NULL) ||
             (p_afe->set_balance_mask == NULL) || (p_afe->set_fets == NULL))
    {
        status = BMS_ERR_PARAM;
    }
    else
    {
        p_core->cfg = *p_cfg;
        p_core->p_afe = p_afe;
        p_core->initialized = false;

        p_core->telemetry.state = BMS_STATE_INIT;
        p_core->telemetry.fault_mask = BMS_FAULT_NONE;
        p_core->telemetry.pack_mv = 0U;
        p_core->telemetry.cell_min_mv = 0U;
        p_core->telemetry.cell_max_mv = 0U;
        p_core->telemetry.cell_delta_mv = 0U;
        p_core->telemetry.current_ma = 0;
        p_core->telemetry.temp_deci_c = 0;
        p_core->telemetry.soc_deci_pct = 0U;
        p_core->telemetry.balance_mask = 0U;
        p_core->telemetry.chg_fet_on = false;
        p_core->telemetry.dsg_fet_on = false;

        if (p_core->p_afe->init(p_core->p_afe->p_ctx) != BMS_OK)
        {
            p_core->telemetry.state = BMS_STATE_FAULT;
            p_core->telemetry.fault_mask |= BMS_FAULT_AFE_COMM;
            status = BMS_ERR_IO;
        }
        else
        {
            /* Fail-safe default: keep charge/discharge FETs OFF until first valid scan. */
            (void)p_core->p_afe->set_balance_mask(p_core->p_afe->p_ctx, 0U);
            (void)p_core->p_afe->set_fets(p_core->p_afe->p_ctx, false, false);
            p_core->initialized = true;
        }
    }

    return status;
}

bms_status_t bms_core_step(bms_core_t *p_core, uint32_t dt_ms)
{
    bms_status_t status = BMS_OK;

    (void)dt_ms; /* Used in SW4 for protection debounce and Coulomb counting. */

    if ((p_core == NULL) || (p_core->initialized == false))
    {
        status = BMS_ERR_STATE;
    }
    else
    {
        bms_status_t read_status =
            p_core->p_afe->read_measurements(p_core->p_afe->p_ctx, &p_core->last_meas);

        if (read_status != BMS_OK)
        {
            bms_core_fail_safe_off(p_core, BMS_FAULT_AFE_COMM);
            status = BMS_ERR_IO;
        }
        else if (p_core->last_meas.cell_count < p_core->cfg.series_cells)
        {
            bms_core_fail_safe_off(p_core, BMS_FAULT_OPEN_WIRE);
            status = BMS_ERR_IO;
        }
        else
        {
            bms_core_aggregate_cells(p_core);
            p_core->telemetry.current_ma = p_core->last_meas.current_ma;
            p_core->telemetry.temp_deci_c = p_core->last_meas.temp_deci_c;

            /* SW4 extension point:
             *   1. Protection FSM with debounce & hysteresis (OV/UV/OC/SC/OT/UT/OW)
             *   2. Passive balancing mask computation
             *   3. OCV initialization + Coulomb counting SoC update
             */
            if (p_core->telemetry.state == BMS_STATE_INIT)
            {
                p_core->telemetry.state = BMS_STATE_NORMAL;
            }
        }
    }

    return status;
}

const bms_telemetry_t *bms_core_get_telemetry(const bms_core_t *p_core)
{
    const bms_telemetry_t *p_telemetry = NULL;

    if (p_core != NULL)
    {
        p_telemetry = &p_core->telemetry;
    }

    return p_telemetry;
}

// +--------------------------------------------------------------------------+
// |                          Private Functions Definitions                   |
// +--------------------------------------------------------------------------+

static void bms_core_aggregate_cells(bms_core_t *p_core)
{
    uint32_t sum_mv = 0U;
    uint16_t min_mv = UINT16_MAX;
    uint16_t max_mv = 0U;
    uint8_t idx = 0U;

    for (idx = 0U; idx < p_core->cfg.series_cells; idx++)
    {
        uint16_t cell_mv = p_core->last_meas.cell_mv[idx];
        sum_mv += (uint32_t)cell_mv;
        if (cell_mv < min_mv)
        {
            min_mv = cell_mv;
        }
        if (cell_mv > max_mv)
        {
            max_mv = cell_mv;
        }
    }

    p_core->telemetry.pack_mv = sum_mv;
    p_core->telemetry.cell_min_mv = min_mv;
    p_core->telemetry.cell_max_mv = max_mv;
    p_core->telemetry.cell_delta_mv = (max_mv >= min_mv) ? (uint16_t)(max_mv - min_mv) : 0U;
}

static void bms_core_fail_safe_off(bms_core_t *p_core, uint32_t fault_flag)
{
    p_core->telemetry.state = BMS_STATE_FAULT;
    p_core->telemetry.fault_mask |= fault_flag;
    p_core->telemetry.balance_mask = 0U;
    p_core->telemetry.chg_fet_on = false;
    p_core->telemetry.dsg_fet_on = false;

    (void)p_core->p_afe->set_balance_mask(p_core->p_afe->p_ctx, 0U);
    (void)p_core->p_afe->set_fets(p_core->p_afe->p_ctx, false, false);
}
