// +--------------------------------------------------------------------------+
// |                                  Includes                                |
// +--------------------------------------------------------------------------+

#include "bms_soc.h"

#include <stddef.h>

// +--------------------------------------------------------------------------+
// |                          Private Definitions and Macros                  |
// +--------------------------------------------------------------------------+

/** @brief Conversion factor: 1 mAh = 3600 s * 1000 ms/s = 3,600,000 mA*ms. */
#define BMS_SOC_MA_MS_PER_MAH       (3600000LL)

/** @brief Full-scale SoC in 0.1% units (100.0%). */
#define BMS_SOC_FULL_DECI_PCT       (1000U)

// +--------------------------------------------------------------------------+
// |                             Private Typedef structs                      |
// +--------------------------------------------------------------------------+

typedef struct
{
    uint16_t mv;       /**< Resting LiFePO4 cell voltage (mV) */
    uint16_t deci_pct; /**< Corresponding SoC (0.1% units) */
} bms_soc_ocv_pt_t;

// +--------------------------------------------------------------------------+
// |                          Private Variable Declarations                   |
// +--------------------------------------------------------------------------+

/**
 * @brief Typical resting LiFePO4 (3.2 V nominal) OCV-to-SoC lookup table.
 *
 * Note: LFP has a flat mid-SoC plateau (3.25-3.33 V). OCV is used mainly to
 * seed boot SoC; Coulomb counting + 0%/100% anchoring track runtime SoC.
 */
static const bms_soc_ocv_pt_t s_bms_soc_lfp_lut[] =
{
    { 2500U,    0U },
    { 2800U,   50U },
    { 3000U,  100U },
    { 3150U,  150U },
    { 3200U,  200U },
    { 3250U,  300U },
    { 3275U,  400U },
    { 3290U,  500U },
    { 3305U,  600U },
    { 3320U,  700U },
    { 3335U,  800U },
    { 3360U,  900U },
    { 3450U,  950U },
    { 3650U, 1000U }
};

#define BMS_SOC_LUT_LEN (sizeof(s_bms_soc_lfp_lut) / sizeof(s_bms_soc_lfp_lut[0]))

// +--------------------------------------------------------------------------+
// |                          Private Functions Prototypes                    |
// +--------------------------------------------------------------------------+

static uint16_t bms_soc_ocv_lookup(uint16_t cell_mv);
static void bms_soc_clamp_and_compute(bms_soc_t *p_soc);

// +--------------------------------------------------------------------------+
// |                          Public Functions Definitions                    |
// +--------------------------------------------------------------------------+

bms_status_t bms_soc_init(bms_soc_t *p_soc,
                          uint32_t capacity_mah,
                          int32_t zero_deadband_ma)
{
    bms_status_t status = BMS_OK;

    if ((p_soc == NULL) || (capacity_mah == 0U) || (zero_deadband_ma < 0))
    {
        status = BMS_ERR_PARAM;
    }
    else
    {
        p_soc->capacity_ma_ms = (int64_t)capacity_mah * BMS_SOC_MA_MS_PER_MAH;
        p_soc->remaining_ma_ms = 0LL;
        p_soc->zero_deadband_ma = zero_deadband_ma;
        p_soc->soc_deci_pct = 0U;
        p_soc->initialized = false;
    }

    return status;
}

uint16_t bms_soc_init_from_ocv(bms_soc_t *p_soc, uint16_t cell_avg_mv)
{
    uint16_t soc = 0U;

    if ((p_soc != NULL) && (p_soc->capacity_ma_ms > 0LL))
    {
        soc = bms_soc_ocv_lookup(cell_avg_mv);
        p_soc->soc_deci_pct = soc;
        p_soc->remaining_ma_ms =
            (p_soc->capacity_ma_ms * (int64_t)soc) / (int64_t)BMS_SOC_FULL_DECI_PCT;
        p_soc->initialized = true;
    }

    return soc;
}

uint16_t bms_soc_update(bms_soc_t *p_soc,
                        int32_t current_ma,
                        uint32_t dt_ms,
                        bool anchor_100,
                        bool anchor_0)
{
    uint16_t soc = 0U;

    if ((p_soc != NULL) && (p_soc->capacity_ma_ms > 0LL))
    {
        if (anchor_100 != false)
        {
            p_soc->remaining_ma_ms = p_soc->capacity_ma_ms;
            p_soc->soc_deci_pct = BMS_SOC_FULL_DECI_PCT;
        }
        else if (anchor_0 != false)
        {
            p_soc->remaining_ma_ms = 0LL;
            p_soc->soc_deci_pct = 0U;
        }
        else
        {
            int32_t abs_ma = (current_ma >= 0) ? current_ma : (-current_ma);
            if (abs_ma > p_soc->zero_deadband_ma)
            {
                p_soc->remaining_ma_ms += (int64_t)current_ma * (int64_t)dt_ms;
                bms_soc_clamp_and_compute(p_soc);
            }
        }

        soc = p_soc->soc_deci_pct;
    }

    return soc;
}

// +--------------------------------------------------------------------------+
// |                          Private Functions Definitions                   |
// +--------------------------------------------------------------------------+

static uint16_t bms_soc_ocv_lookup(uint16_t cell_mv)
{
    uint16_t result = 0U;
    size_t last_idx = BMS_SOC_LUT_LEN - 1U;

    if (cell_mv <= s_bms_soc_lfp_lut[0].mv)
    {
        result = s_bms_soc_lfp_lut[0].deci_pct;
    }
    else if (cell_mv >= s_bms_soc_lfp_lut[last_idx].mv)
    {
        result = s_bms_soc_lfp_lut[last_idx].deci_pct;
    }
    else
    {
        size_t idx = 0U;
        for (idx = 0U; idx < last_idx; idx++)
        {
            uint16_t v_lo = s_bms_soc_lfp_lut[idx].mv;
            uint16_t v_hi = s_bms_soc_lfp_lut[idx + 1U].mv;
            if ((cell_mv >= v_lo) && (cell_mv <= v_hi))
            {
                uint32_t s_lo = (uint32_t)s_bms_soc_lfp_lut[idx].deci_pct;
                uint32_t s_hi = (uint32_t)s_bms_soc_lfp_lut[idx + 1U].deci_pct;
                uint32_t dv = (uint32_t)(v_hi - v_lo);
                uint32_t ds = s_hi - s_lo;
                uint32_t frac = (uint32_t)(cell_mv - v_lo);

                result = (uint16_t)(s_lo + ((ds * frac) / dv));
                break;
            }
        }
    }

    return result;
}

static void bms_soc_clamp_and_compute(bms_soc_t *p_soc)
{
    if (p_soc->remaining_ma_ms < 0LL)
    {
        p_soc->remaining_ma_ms = 0LL;
    }
    else if (p_soc->remaining_ma_ms > p_soc->capacity_ma_ms)
    {
        p_soc->remaining_ma_ms = p_soc->capacity_ma_ms;
    }
    else
    {
        /* Value already within [0, capacity_ma_ms]. */
    }

    p_soc->soc_deci_pct = (uint16_t)((p_soc->remaining_ma_ms * (int64_t)BMS_SOC_FULL_DECI_PCT) /
                                     p_soc->capacity_ma_ms);
}
