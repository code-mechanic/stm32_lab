// +--------------------------------------------------------------------------+
// |                                  Includes                                |
// +--------------------------------------------------------------------------+

#include "bsp_gpio.h"
#include "bms_hw_pins.h"

// +--------------------------------------------------------------------------+
// |                          Private Variable Declarations                   |
// +--------------------------------------------------------------------------+

static volatile bool s_bsp_gpio_alert_latched = false;

// +--------------------------------------------------------------------------+
// |                          Public Functions Definitions                    |
// +--------------------------------------------------------------------------+

void bsp_gpio_init(void)
{
    GPIO_InitTypeDef gpio_init = {0};

    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    /* Fail-safe: force outputs LOW (FETs OFF) before switching pin mode. */
    HAL_GPIO_WritePin(BMS_PIN_FET_GPIO_PORT,
                      BMS_PIN_CHG_EN_PIN | BMS_PIN_DSG_EN_PIN | BMS_PIN_PRECHG_EN_PIN,
                      GPIO_PIN_RESET);

    gpio_init.Pin = BMS_PIN_CHG_EN_PIN | BMS_PIN_DSG_EN_PIN | BMS_PIN_PRECHG_EN_PIN;
    gpio_init.Mode = GPIO_MODE_OUTPUT_PP;
    gpio_init.Pull = GPIO_NOPULL;
    gpio_init.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(BMS_PIN_FET_GPIO_PORT, &gpio_init);

    /* BQ76925 ALERT is active-LOW open-drain; internal pull-up protects floating bench pins. */
    gpio_init.Pin = BMS_PIN_ALERT_PIN;
    gpio_init.Mode = GPIO_MODE_IT_FALLING;
    gpio_init.Pull = GPIO_PULLUP;
    gpio_init.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(BMS_PIN_ALERT_PORT, &gpio_init);

    s_bsp_gpio_alert_latched = false;

    HAL_NVIC_SetPriority(BMS_PIN_ALERT_IRQn, 5U, 0U);
    HAL_NVIC_EnableIRQ(BMS_PIN_ALERT_IRQn);
}

void bsp_gpio_set_fets(bool chg_on, bool dsg_on)
{
    HAL_GPIO_WritePin(BMS_PIN_FET_GPIO_PORT,
                      BMS_PIN_CHG_EN_PIN,
                      (chg_on != false) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(BMS_PIN_FET_GPIO_PORT,
                      BMS_PIN_DSG_EN_PIN,
                      (dsg_on != false) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void bsp_gpio_set_precharge(bool on)
{
    HAL_GPIO_WritePin(BMS_PIN_FET_GPIO_PORT,
                      BMS_PIN_PRECHG_EN_PIN,
                      (on != false) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

bool bsp_gpio_alert_pending(void)
{
    return s_bsp_gpio_alert_latched;
}

void bsp_gpio_alert_clear(void)
{
    s_bsp_gpio_alert_latched = false;
}

void bsp_gpio_alert_isr(void)
{
    s_bsp_gpio_alert_latched = true;
}
