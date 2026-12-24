// +--------------------------------------------------------------------------+
// |                                  Includes                                |
// +--------------------------------------------------------------------------+

#include "bms_balance.h"

#include <stddef.h>

// +--------------------------------------------------------------------------+
// |                          Public Functions Definitions                    |
// +--------------------------------------------------------------------------+

void bms_balance_init(bms_balance_t *p_bal)
{
    if (p_bal != NULL)
    {
        p_bal->phase_elapsed_ms = 0U;
        p_bal->odd_phase = false;
        p_bal->active_mask = 0U;
    }
}

uint8_t bms_balance_step(bms_balance_t *p_bal,
                         const bms_config_t *p_cfg,
                         const bms_meas_t *p_meas,
                         uint16_t cell_min_mv,
                         uint16_t cell_max_mv,
                         uint32_t fault_mask,
                         uint32_t dt_ms)
{
    uint8_t out_mask = 0U;

    if ((p_bal != NULL) && (p_cfg != NULL) && (p_meas != NULL))
    {
        bool allowed = (fault_mask == BMS_FAULT_NONE) &&
                       (cell_max_mv >= p_cfg->balance_start_mv) &&
                       (p_meas->current_ma >= p_cfg->balance_max_dsg_ma);

        if (allowed == false)
        {
            p_bal->phase_elapsed_ms = 0U;
            p_bal->active_mask = 0U;
        }
        else
        {
            uint8_t even_mask = 0U;
            uint8_t odd_mask = 0U;
            uint8_t idx = 0U;

            for (idx = 0U; idx < p_cfg->series_cells; idx++)
            {
                uint16_t cell_mv = p_meas->cell_mv[idx];
                uint16_t spread_mv = (cell_mv > cell_min_mv)
                                     ? (uint16_t)(cell_mv - cell_min_mv)
                                     : 0U;

                if ((cell_mv >= p_cfg->balance_start_mv) &&
                    (spread_mv >= p_cfg->balance_delta_mv))
                {
                    if ((idx & 1U) == 0U)
                    {
                        even_mask |= (uint8_t)(1U << idx);
                    }
                    else
                    {
                        odd_mask |= (uint8_t)(1U << idx);
                    }
                }
            }

            /* Alternate odd/even phases only when both sets have candidates.
             * Guarantees no two adjacent BQ76925 balancing FETs turn on together. */
            if ((even_mask != 0U) && (odd_mask != 0U))
            {
                p_bal->phase_elapsed_ms += dt_ms;
                if (p_bal->phase_elapsed_ms >= p_cfg->balance_phase_ms)
                {
                    p_bal->phase_elapsed_ms = 0U;
                    p_bal->odd_phase = (p_bal->odd_phase == false);
                }

                out_mask = (p_bal->odd_phase != false) ? odd_mask : even_mask;
            }
            else if (even_mask != 0U)
            {
                p_bal->phase_elapsed_ms = 0U;
                p_bal->odd_phase = false;
                out_mask = even_mask;
            }
            else if (odd_mask != 0U)
            {
                p_bal->phase_elapsed_ms = 0U;
                p_bal->odd_phase = true;
                out_mask = odd_mask;
            }
            else
            {
                p_bal->phase_elapsed_ms = 0U;
                out_mask = 0U;
            }

            p_bal->active_mask = out_mask;
        }
    }

    return out_mask;
}
