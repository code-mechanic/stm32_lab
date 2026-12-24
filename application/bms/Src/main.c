// +--------------------------------------------------------------------------+
// |                                  Includes                                |
// +--------------------------------------------------------------------------+

#include "main.h"
#include "bms_config.h"
#include "bms_core.h"
#include "bsp_gpio.h"
#include "log.h"

// +--------------------------------------------------------------------------+
// |                          Global Variable Declarations                    |
// +--------------------------------------------------------------------------+

UART_HandleTypeDef g_bms_app_huart2;

// +--------------------------------------------------------------------------+
// |                          Private Variable Declarations                   |
// +--------------------------------------------------------------------------+

static bms_core_t s_bms_app_core;

static const bms_config_t s_bms_app_cfg =
{
    .series_cells         = BMS_CFG_SERIES_CELLS,
    .nominal_capacity_mah = BMS_CFG_NOMINAL_CAPACITY_MAH,
    .cell_ov_trip_mv      = BMS_CFG_CELL_OV_TRIP_MV,
    .cell_ov_recover_mv   = BMS_CFG_CELL_OV_RECOVER_MV,
    .cell_uv_trip_mv      = BMS_CFG_CELL_UV_TRIP_MV,
    .cell_uv_recover_mv   = BMS_CFG_CELL_UV_RECOVER_MV,
    .chg_oc_trip_ma       = BMS_CFG_CHG_OC_TRIP_MA,
    .chg_oc_recover_ma    = BMS_CFG_CHG_OC_RECOVER_MA,
    .dsg_oc_trip_ma       = BMS_CFG_DSG_OC_TRIP_MA,
    .dsg_oc_recover_ma    = BMS_CFG_DSG_OC_RECOVER_MA,
    .volt_debounce_ms     = BMS_CFG_VOLT_DEBOUNCE_MS,
    .curr_debounce_ms     = BMS_CFG_CURR_DEBOUNCE_MS,
    .temp_debounce_ms     = BMS_CFG_TEMP_DEBOUNCE_MS,
    .chg_ot_trip_deci_c   = BMS_CFG_CHG_OT_TRIP_DECI_C,
    .dsg_ot_trip_deci_c   = BMS_CFG_DSG_OT_TRIP_DECI_C,
    .chg_ut_trip_deci_c   = BMS_CFG_CHG_UT_TRIP_DECI_C,
    .dsg_ut_trip_deci_c   = BMS_CFG_DSG_UT_TRIP_DECI_C,
    .temp_hyst_deci_c     = BMS_CFG_TEMP_HYST_DECI_C,
    .balance_start_mv     = BMS_CFG_BALANCE_START_MV,
    .balance_delta_mv     = BMS_CFG_BALANCE_DELTA_MV,
    .balance_max_dsg_ma   = BMS_CFG_BALANCE_MAX_DSG_MA,
    .balance_phase_ms     = BMS_CFG_BALANCE_PHASE_MS,
    .soc_zero_deadband_ma = BMS_CFG_SOC_ZERO_DEADBAND_MA
};

// +--------------------------------------------------------------------------+
// |                          Private Functions Prototypes                    |
// +--------------------------------------------------------------------------+

static void bms_app_system_clock_config(void);
static void bms_app_gpio_init(void);
static void bms_app_usart2_init(void);
static void bms_app_uart_log_write(const uint8_t *p_data, uint16_t len);
static void bms_app_log_telemetry(const bms_telemetry_t *p_tel);
static const bms_afe_if_t *bms_app_select_afe(void);

// +--------------------------------------------------------------------------+
// |                          Public Functions Definitions                    |
// +--------------------------------------------------------------------------+

int main(void)
{
    uint32_t last_step_ms = 0U;
    uint32_t last_log_ms = 0U;
    const bms_afe_if_t *p_afe = NULL;

    (void)HAL_Init();
    bms_app_system_clock_config();

    bms_app_gpio_init();
    bsp_gpio_init();
    bms_app_usart2_init();

    log_init(bms_app_uart_log_write, HAL_GetTick);
    log_set_level(LOG_LEVEL_DEBUG);

    log_raw("\r\n========================================\r\n");
    LOG_I("BMS", "STM32 Lab - 4S1P LiFePO4 3.2Ah BMS (SW4)");
    LOG_U32(LOG_LEVEL_INFO, "CLK", "SYSCLK Hz = ", SystemCoreClock);
    LOG_I("BMS", (BMS_CFG_USE_MOCK_AFE != 0U) ? "AFE backend: MOCK" : "AFE backend: BQ76925");
    log_raw("========================================\r\n");

    p_afe = bms_app_select_afe();
    if (bms_core_init(&s_bms_app_core, &s_bms_app_cfg, p_afe) != BMS_OK)
    {
        LOG_E("BMS", "bms_core_init failed");
        Error_Handler();
    }

    last_step_ms = HAL_GetTick();
    last_log_ms = last_step_ms;

    while (1)
    {
        uint32_t now_ms = HAL_GetTick();

        if ((now_ms - last_step_ms) >= BMS_CFG_STEP_PERIOD_MS)
        {
            uint32_t dt_ms = now_ms - last_step_ms;
            last_step_ms = now_ms;
            (void)bms_core_step(&s_bms_app_core, dt_ms);
        }

        if ((now_ms - last_log_ms) >= BMS_CFG_LOG_PERIOD_MS)
        {
            last_log_ms = now_ms;
            HAL_GPIO_TogglePin(LD2_GPIO_PORT, LD2_PIN);
            bms_app_log_telemetry(bms_core_get_telemetry(&s_bms_app_core));
        }
    }

    return 0;
}

void Error_Handler(void)
{
    __disable_irq();
    while (1)
    {
    }
}

// +--------------------------------------------------------------------------+
// |                          Private Functions Definitions                   |
// +--------------------------------------------------------------------------+

static const bms_afe_if_t *bms_app_select_afe(void)
{
    const bms_afe_if_t *p_afe = NULL;

#if (BMS_CFG_USE_MOCK_AFE != 0U)
    p_afe = afe_mock_get_if();
#else
    /* SW3 extension point: return drv_bq76925_get_if() once implemented. */
    p_afe = NULL;
#endif

    return p_afe;
}

static void bms_app_log_telemetry(const bms_telemetry_t *p_tel)
{
    if (p_tel != NULL)
    {
        LOG_U32(LOG_LEVEL_INFO, "BMS", "state = ", (uint32_t)p_tel->state);
        LOG_U32(LOG_LEVEL_INFO, "BMS", "pack_mv = ", p_tel->pack_mv);
        LOG_U32(LOG_LEVEL_INFO, "BMS", "cell_min_mv = ", (uint32_t)p_tel->cell_min_mv);
        LOG_U32(LOG_LEVEL_INFO, "BMS", "cell_max_mv = ", (uint32_t)p_tel->cell_max_mv);
        LOG_U32(LOG_LEVEL_INFO, "BMS", "cell_delta_mv = ", (uint32_t)p_tel->cell_delta_mv);
        LOG_I32(LOG_LEVEL_INFO, "BMS", "current_ma = ", p_tel->current_ma);
        LOG_I32(LOG_LEVEL_INFO, "BMS", "temp_deci_c = ", (int32_t)p_tel->temp_deci_c);
        LOG_U32(LOG_LEVEL_INFO, "BMS", "soc_deci_pct = ", (uint32_t)p_tel->soc_deci_pct);
        LOG_HEX32(LOG_LEVEL_INFO, "BMS", "bal_mask = ", (uint32_t)p_tel->balance_mask);
        LOG_U32(LOG_LEVEL_INFO, "BMS", "chg_fet = ", (p_tel->chg_fet_on != false) ? 1U : 0U);
        LOG_U32(LOG_LEVEL_INFO, "BMS", "dsg_fet = ", (p_tel->dsg_fet_on != false) ? 1U : 0U);
        LOG_HEX32(LOG_LEVEL_INFO, "BMS", "faults = ", p_tel->fault_mask);
    }
}

/**
 * @brief System Clock Configuration (HSI 16 MHz -> PLL -> 170 MHz SYSCLK)
 */
static void bms_app_system_clock_config(void)
{
    RCC_OscInitTypeDef rcc_osc_init = {0};
    RCC_ClkInitTypeDef rcc_clk_init = {0};

    (void)HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1_BOOST);

    rcc_osc_init.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    rcc_osc_init.HSIState = RCC_HSI_ON;
    rcc_osc_init.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    rcc_osc_init.PLL.PLLState = RCC_PLL_ON;
    rcc_osc_init.PLL.PLLSource = RCC_PLLSOURCE_HSI;
    rcc_osc_init.PLL.PLLM = RCC_PLLM_DIV4;
    rcc_osc_init.PLL.PLLN = 85;
    rcc_osc_init.PLL.PLLP = RCC_PLLP_DIV2;
    rcc_osc_init.PLL.PLLQ = RCC_PLLQ_DIV2;
    rcc_osc_init.PLL.PLLR = RCC_PLLR_DIV2;
    if (HAL_RCC_OscConfig(&rcc_osc_init) != HAL_OK)
    {
        Error_Handler();
    }

    rcc_clk_init.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                             | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    rcc_clk_init.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    rcc_clk_init.AHBCLKDivider = RCC_SYSCLK_DIV1;
    rcc_clk_init.APB1CLKDivider = RCC_HCLK_DIV1;
    rcc_clk_init.APB2CLKDivider = RCC_HCLK_DIV1;
    if (HAL_RCC_ClockConfig(&rcc_clk_init, FLASH_LATENCY_4) != HAL_OK)
    {
        Error_Handler();
    }
}

static void bms_app_gpio_init(void)
{
    GPIO_InitTypeDef gpio_init = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();

    HAL_GPIO_WritePin(LD2_GPIO_PORT, LD2_PIN, GPIO_PIN_RESET);

    gpio_init.Pin = LD2_PIN;
    gpio_init.Mode = GPIO_MODE_OUTPUT_PP;
    gpio_init.Pull = GPIO_NOPULL;
    gpio_init.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(LD2_GPIO_PORT, &gpio_init);
}

static void bms_app_usart2_init(void)
{
    g_bms_app_huart2.Instance = VCP_UART_INSTANCE;
    g_bms_app_huart2.Init.BaudRate = VCP_UART_BAUDRATE;
    g_bms_app_huart2.Init.WordLength = UART_WORDLENGTH_8B;
    g_bms_app_huart2.Init.StopBits = UART_STOPBITS_1;
    g_bms_app_huart2.Init.Parity = UART_PARITY_NONE;
    g_bms_app_huart2.Init.Mode = UART_MODE_TX_RX;
    g_bms_app_huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    g_bms_app_huart2.Init.OverSampling = UART_OVERSAMPLING_16;
    g_bms_app_huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
    g_bms_app_huart2.Init.ClockPrescaler = UART_PRESCALER_DIV1;
    g_bms_app_huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
    if (HAL_UART_Init(&g_bms_app_huart2) != HAL_OK)
    {
        Error_Handler();
    }
}

// +--------------------------------------------------------------------------+
// |                           Private Callback Handlers                      |
// +--------------------------------------------------------------------------+

static void bms_app_uart_log_write(const uint8_t *p_data, uint16_t len)
{
    (void)HAL_UART_Transmit(&g_bms_app_huart2, p_data, len, HAL_MAX_DELAY);
}
