// +--------------------------------------------------------------------------+
// |                                  Includes                                |
// +--------------------------------------------------------------------------+

#include "bms_ntc.h"

#include <stddef.h>

// +--------------------------------------------------------------------------+
// |                             Private Typedef structs                      |
// +--------------------------------------------------------------------------+

typedef struct
{
    int16_t  deci_c;   /**< Temperature in 0.1 degC */
    uint16_t ratio_pm; /**< Divider ratio (V_ntc / V_tb) * 10000 */
} bms_ntc_lut_pt_t;

// +--------------------------------------------------------------------------+
// |                          Private Variable Declarations                   |
// +--------------------------------------------------------------------------+

/**
 * @brief 103AT-11 (R25 = 10 kOhm, B = 3435 K) + R_pu = 10 kOhm + RTB = 90 Ohm.
 *
 * Ratio decreases monotonically with increasing temperature.
 */
static const bms_ntc_lut_pt_t s_bms_ntc_103at_lut[] =
{
    { -200, 8848U },
    { -150, 8552U },
    { -100, 8210U },
    {  -50, 7824U },
    {    0, 7399U },
    {   50, 6941U },
    {  100, 6460U },
    {  150, 5965U },
    {  200, 5467U },
    {  250, 4978U },
    {  300, 4504U },
    {  350, 4054U },
    {  400, 3634U },
    {  450, 3245U },
    {  500, 2890U },
    {  550, 2569U },
    {  600, 2281U },
    {  650, 2023U },
    {  700, 1795U },
    {  750, 1593U },
    {  800, 1415U }
};

#define BMS_NTC_LUT_LEN (sizeof(s_bms_ntc_103at_lut) / sizeof(s_bms_ntc_103at_lut[0]))

// +--------------------------------------------------------------------------+
// |                          Public Functions Definitions                    |
// +--------------------------------------------------------------------------+

bms_status_t bms_ntc_mv_to_deci_c(uint16_t v_ntc_mv,
                                  uint16_t vref_mv,
                                  int16_t *p_out)
{
    bms_status_t status = BMS_OK;

    if ((p_out == NULL) || (vref_mv == 0U))
    {
        status = BMS_ERR_PARAM;
    }
    else
    {
        uint32_t ratio_u32 = ((uint32_t)v_ntc_mv * 10000U) / (uint32_t)vref_mv;
        uint16_t ratio_pm = (ratio_u32 > 10000U) ? 10000U : (uint16_t)ratio_u32;
        size_t last_idx = BMS_NTC_LUT_LEN - 1U;

        if (ratio_pm >= s_bms_ntc_103at_lut[0].ratio_pm)
        {
            *p_out = s_bms_ntc_103at_lut[0].deci_c;
        }
        else if (ratio_pm <= s_bms_ntc_103at_lut[last_idx].ratio_pm)
        {
            *p_out = s_bms_ntc_103at_lut[last_idx].deci_c;
        }
        else
        {
            size_t idx = 0U;
            for (idx = 0U; idx < last_idx; idx++)
            {
                uint16_t r_hi = s_bms_ntc_103at_lut[idx].ratio_pm;
                uint16_t r_lo = s_bms_ntc_103at_lut[idx + 1U].ratio_pm;
                if ((ratio_pm <= r_hi) && (ratio_pm >= r_lo))
                {
                    int32_t t_lo = (int32_t)s_bms_ntc_103at_lut[idx].deci_c;
                    int32_t t_hi = (int32_t)s_bms_ntc_103at_lut[idx + 1U].deci_c;
                    int32_t dr = (int32_t)(r_hi - r_lo);
                    int32_t num = (t_hi - t_lo) * (int32_t)(r_hi - ratio_pm);

                    *p_out = (int16_t)(t_lo + (num / dr));
                    break;
                }
            }
        }
    }

    return status;
}
