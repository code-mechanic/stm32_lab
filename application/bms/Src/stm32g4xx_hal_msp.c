// +--------------------------------------------------------------------------+
// |                                  Includes                                |
// +--------------------------------------------------------------------------+

#include "main.h"
#include "bms_hw_pins.h"

// +--------------------------------------------------------------------------+
// |                             Externed variables                           |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                          Private Definitions and Macros                  |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                             Private Typedef enums                        |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                             Private Typedef structs                      |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                          Private Variable Declarations                   |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                          Global Variable Declarations                    |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                          Private Functions Prototypes                    |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                          Public Functions Definitions                    |
// +--------------------------------------------------------------------------+

void HAL_MspInit(void)
{
    __HAL_RCC_SYSCFG_CLK_ENABLE();
    __HAL_RCC_PWR_CLK_ENABLE();

    /* Disable internal dead battery pull-down resistors on UCPD pins */
    HAL_PWREx_DisableUCPDDeadBattery();
}

void HAL_UART_MspInit(UART_HandleTypeDef *huart)
{
    if (huart->Instance == VCP_UART_INSTANCE)
    {
        GPIO_InitTypeDef GPIO_InitStruct = {0};

        __HAL_RCC_USART2_CLK_ENABLE();
        __HAL_RCC_GPIOA_CLK_ENABLE();

        GPIO_InitStruct.Pin = VCP_UART_TX_PIN | VCP_UART_RX_PIN;
        GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
        GPIO_InitStruct.Pull = GPIO_NOPULL;
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
        GPIO_InitStruct.Alternate = VCP_UART_GPIO_AF;
        HAL_GPIO_Init(VCP_UART_GPIO_PORT, &GPIO_InitStruct);
    }
}

void HAL_UART_MspDeInit(UART_HandleTypeDef *huart)
{
    if (huart->Instance == VCP_UART_INSTANCE)
    {
        __HAL_RCC_USART2_CLK_DISABLE();
        HAL_GPIO_DeInit(VCP_UART_GPIO_PORT, VCP_UART_TX_PIN | VCP_UART_RX_PIN);
    }
}

void HAL_I2C_MspInit(I2C_HandleTypeDef *hi2c)
{
    if (hi2c->Instance == BMS_PIN_I2C_INSTANCE)
    {
        GPIO_InitTypeDef gpio_init = {0};
        RCC_PeriphCLKInitTypeDef periph_clk = {0};

        periph_clk.PeriphClockSelection = RCC_PERIPHCLK_I2C1;
        periph_clk.I2c1ClockSelection = RCC_I2C1CLKSOURCE_PCLK1;
        (void)HAL_RCCEx_PeriphCLKConfig(&periph_clk);

        __HAL_RCC_GPIOB_CLK_ENABLE();
        __HAL_RCC_I2C1_CLK_ENABLE();

        gpio_init.Pin = BMS_PIN_I2C_SCL_PIN | BMS_PIN_I2C_SDA_PIN;
        gpio_init.Mode = GPIO_MODE_AF_OD;
        gpio_init.Pull = GPIO_PULLUP;
        gpio_init.Speed = GPIO_SPEED_FREQ_LOW;
        gpio_init.Alternate = BMS_PIN_I2C_GPIO_AF;
        HAL_GPIO_Init(BMS_PIN_I2C_GPIO_PORT, &gpio_init);
    }
}

void HAL_I2C_MspDeInit(I2C_HandleTypeDef *hi2c)
{
    if (hi2c->Instance == BMS_PIN_I2C_INSTANCE)
    {
        __HAL_RCC_I2C1_CLK_DISABLE();
        HAL_GPIO_DeInit(BMS_PIN_I2C_GPIO_PORT, BMS_PIN_I2C_SCL_PIN | BMS_PIN_I2C_SDA_PIN);
    }
}

void HAL_ADC_MspInit(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == BMS_PIN_ADC_INSTANCE)
    {
        GPIO_InitTypeDef gpio_init = {0};
        RCC_PeriphCLKInitTypeDef periph_clk = {0};

        periph_clk.PeriphClockSelection = RCC_PERIPHCLK_ADC12;
        periph_clk.Adc12ClockSelection = RCC_ADC12CLKSOURCE_SYSCLK;
        (void)HAL_RCCEx_PeriphCLKConfig(&periph_clk);

        __HAL_RCC_ADC12_CLK_ENABLE();
        __HAL_RCC_GPIOA_CLK_ENABLE();
        __HAL_RCC_GPIOB_CLK_ENABLE();
        __HAL_RCC_GPIOC_CLK_ENABLE();

        gpio_init.Mode = GPIO_MODE_ANALOG;
        gpio_init.Pull = GPIO_NOPULL;

        gpio_init.Pin = BMS_PIN_VCOUT_PIN | BMS_PIN_VIOUT_PIN;
        HAL_GPIO_Init(BMS_PIN_VCOUT_PORT, &gpio_init);

        gpio_init.Pin = BMS_PIN_VREF_PIN;
        HAL_GPIO_Init(BMS_PIN_VREF_PORT, &gpio_init);

        gpio_init.Pin = BMS_PIN_NTC_PIN;
        HAL_GPIO_Init(BMS_PIN_NTC_PORT, &gpio_init);
    }
}

void HAL_ADC_MspDeInit(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == BMS_PIN_ADC_INSTANCE)
    {
        __HAL_RCC_ADC12_CLK_DISABLE();
        HAL_GPIO_DeInit(BMS_PIN_VCOUT_PORT, BMS_PIN_VCOUT_PIN | BMS_PIN_VIOUT_PIN);
        HAL_GPIO_DeInit(BMS_PIN_VREF_PORT, BMS_PIN_VREF_PIN);
        HAL_GPIO_DeInit(BMS_PIN_NTC_PORT, BMS_PIN_NTC_PIN);
    }
}

// +--------------------------------------------------------------------------+
// |                          Private Functions Definitions                   |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                           Private Callback Handlers                      |
// +--------------------------------------------------------------------------+
