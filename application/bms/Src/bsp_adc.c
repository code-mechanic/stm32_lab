// +--------------------------------------------------------------------------+
// |                                  Includes                                |
// +--------------------------------------------------------------------------+

#include "bsp_adc.h"
#include "bms_hw_pins.h"

// +--------------------------------------------------------------------------+
// |                          Private Definitions and Macros                  |
// +--------------------------------------------------------------------------+

#define BSP_ADC_MAX_CODE            (4095U)
#define BSP_ADC_MAX_SAMPLES         (64U)
#define BSP_ADC_TIMEOUT_MS          (10U)

// +--------------------------------------------------------------------------+
// |                          Global Variable Declarations                    |
// +--------------------------------------------------------------------------+

ADC_HandleTypeDef g_bsp_adc_handle;

// +--------------------------------------------------------------------------+
// |                          Public Functions Definitions                    |
// +--------------------------------------------------------------------------+

bms_status_t bsp_adc_init(void)
{
    bms_status_t status = BMS_OK;

    g_bsp_adc_handle.Instance = BMS_PIN_ADC_INSTANCE;
    g_bsp_adc_handle.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
    g_bsp_adc_handle.Init.Resolution = ADC_RESOLUTION_12B;
    g_bsp_adc_handle.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    g_bsp_adc_handle.Init.GainCompensation = 0U;
    g_bsp_adc_handle.Init.ScanConvMode = ADC_SCAN_DISABLE;
    g_bsp_adc_handle.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
    g_bsp_adc_handle.Init.LowPowerAutoWait = DISABLE;
    g_bsp_adc_handle.Init.ContinuousConvMode = DISABLE;
    g_bsp_adc_handle.Init.NbrOfConversion = 1U;
    g_bsp_adc_handle.Init.DiscontinuousConvMode = DISABLE;
    g_bsp_adc_handle.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    g_bsp_adc_handle.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
    g_bsp_adc_handle.Init.DMAContinuousRequests = DISABLE;
    g_bsp_adc_handle.Init.Overrun = ADC_OVR_DATA_OVERWRITTEN;
    g_bsp_adc_handle.Init.OversamplingMode = DISABLE;

    if (HAL_ADC_Init(&g_bsp_adc_handle) != HAL_OK)
    {
        status = BMS_ERR_IO;
    }
    else if (HAL_ADCEx_Calibration_Start(&g_bsp_adc_handle, ADC_SINGLE_ENDED) != HAL_OK)
    {
        status = BMS_ERR_IO;
    }
    else
    {
        /* ADC1 calibrated and ready. */
    }

    return status;
}

bms_status_t bsp_adc_read_avg(uint32_t channel,
                              uint8_t samples,
                              uint16_t *p_raw)
{
    bms_status_t status = BMS_OK;

    if ((p_raw == NULL) || (samples == 0U) || (samples > BSP_ADC_MAX_SAMPLES))
    {
        status = BMS_ERR_PARAM;
    }
    else
    {
        ADC_ChannelConfTypeDef ch_cfg = {0};
        ch_cfg.Channel = channel;
        ch_cfg.Rank = ADC_REGULAR_RANK_1;
        /* Long sample time allows external RC filters to settle completely. */
        ch_cfg.SamplingTime = ADC_SAMPLETIME_247CYCLES_5;
        ch_cfg.SingleDiff = ADC_SINGLE_ENDED;
        ch_cfg.OffsetNumber = ADC_OFFSET_NONE;
        ch_cfg.Offset = 0U;

        if (HAL_ADC_ConfigChannel(&g_bsp_adc_handle, &ch_cfg) != HAL_OK)
        {
            status = BMS_ERR_IO;
        }
        else
        {
            uint32_t acc = 0U;
            uint8_t idx = 0U;

            for (idx = 0U; idx < samples; idx++)
            {
                if (HAL_ADC_Start(&g_bsp_adc_handle) != HAL_OK)
                {
                    status = BMS_ERR_IO;
                    break;
                }
                if (HAL_ADC_PollForConversion(&g_bsp_adc_handle, BSP_ADC_TIMEOUT_MS) != HAL_OK)
                {
                    (void)HAL_ADC_Stop(&g_bsp_adc_handle);
                    status = BMS_ERR_IO;
                    break;
                }
                acc += HAL_ADC_GetValue(&g_bsp_adc_handle);
                (void)HAL_ADC_Stop(&g_bsp_adc_handle);
            }

            if (status == BMS_OK)
            {
                *p_raw = (uint16_t)(acc / (uint32_t)samples);
            }
        }
    }

    return status;
}

uint16_t bsp_adc_raw_to_mv(uint16_t raw, uint16_t vdda_mv)
{
    uint32_t mv = ((uint32_t)raw * (uint32_t)vdda_mv) / BSP_ADC_MAX_CODE;
    return (uint16_t)mv;
}
