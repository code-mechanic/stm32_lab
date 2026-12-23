// +--------------------------------------------------------------------------+
// |                                  Includes                                |
// +--------------------------------------------------------------------------+

#include "main.h"
#include "bms_config.h"

#include <stddef.h>

// +--------------------------------------------------------------------------+
// |                             Private Typedef structs                      |
// +--------------------------------------------------------------------------+

typedef struct
{
    uint32_t sample_count; /**< Number of simulated scans served */
    uint8_t  balance_mask; /**< Last commanded balancing bitmask */
    bool     chg_fet_on;   /**< Last commanded charge FET state */
    bool     dsg_fet_on;   /**< Last commanded discharge FET state */
} afe_mock_ctx_t;

// +--------------------------------------------------------------------------+
// |                          Private Functions Prototypes                    |
// +--------------------------------------------------------------------------+

static bms_status_t afe_mock_init(void *p_ctx);
static bms_status_t afe_mock_read_measurements(void *p_ctx, bms_meas_t *p_out);
static bms_status_t afe_mock_set_balance_mask(void *p_ctx, uint8_t mask);
static bms_status_t afe_mock_set_fets(void *p_ctx, bool chg_on, bool dsg_on);

// +--------------------------------------------------------------------------+
// |                          Private Variable Declarations                   |
// +--------------------------------------------------------------------------+

static afe_mock_ctx_t s_afe_mock_ctx;

static const bms_afe_if_t s_afe_mock_if =
{
    .p_ctx             = &s_afe_mock_ctx,
    .init              = afe_mock_init,
    .read_measurements = afe_mock_read_measurements,
    .set_balance_mask  = afe_mock_set_balance_mask,
    .set_fets          = afe_mock_set_fets
};

// +--------------------------------------------------------------------------+
// |                          Public Functions Definitions                    |
// +--------------------------------------------------------------------------+

const bms_afe_if_t *afe_mock_get_if(void)
{
    return &s_afe_mock_if;
}

// +--------------------------------------------------------------------------+
// |                          Private Functions Definitions                   |
// +--------------------------------------------------------------------------+

static bms_status_t afe_mock_init(void *p_ctx)
{
    bms_status_t status = BMS_OK;
    afe_mock_ctx_t *p_mock = (afe_mock_ctx_t *)p_ctx;

    if (p_mock == NULL)
    {
        status = BMS_ERR_PARAM;
    }
    else
    {
        p_mock->sample_count = 0U;
        p_mock->balance_mask = 0U;
        p_mock->chg_fet_on = false;
        p_mock->dsg_fet_on = false;
    }

    return status;
}

static bms_status_t afe_mock_read_measurements(void *p_ctx, bms_meas_t *p_out)
{
    bms_status_t status = BMS_OK;
    afe_mock_ctx_t *p_mock = (afe_mock_ctx_t *)p_ctx;

    if ((p_mock == NULL) || (p_out == NULL))
    {
        status = BMS_ERR_PARAM;
    }
    else
    {
        /* Nominal resting 4S LiFePO4 values (~3.30 V/cell, 0 mA, 25.0 C). */
        p_out->cell_count = BMS_CFG_SERIES_CELLS;
        p_out->cell_mv[0] = 3300U;
        p_out->cell_mv[1] = 3305U;
        p_out->cell_mv[2] = 3298U;
        p_out->cell_mv[3] = 3302U;
        p_out->current_ma = 0;
        p_out->temp_deci_c = 250;
        p_out->open_wire_detected = false;
        p_out->hw_sc_alert = false;

        p_mock->sample_count++;
    }

    return status;
}

static bms_status_t afe_mock_set_balance_mask(void *p_ctx, uint8_t mask)
{
    bms_status_t status = BMS_OK;
    afe_mock_ctx_t *p_mock = (afe_mock_ctx_t *)p_ctx;

    if (p_mock == NULL)
    {
        status = BMS_ERR_PARAM;
    }
    else
    {
        p_mock->balance_mask = mask;
    }

    return status;
}

static bms_status_t afe_mock_set_fets(void *p_ctx, bool chg_on, bool dsg_on)
{
    bms_status_t status = BMS_OK;
    afe_mock_ctx_t *p_mock = (afe_mock_ctx_t *)p_ctx;

    if (p_mock == NULL)
    {
        status = BMS_ERR_PARAM;
    }
    else
    {
        p_mock->chg_fet_on = chg_on;
        p_mock->dsg_fet_on = dsg_on;
    }

    return status;
}
