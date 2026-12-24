// +--------------------------------------------------------------------------+
// |                                  Includes                                |
// +--------------------------------------------------------------------------+

#include "bsp_i2c.h"
#include "bms_hw_pins.h"

// +--------------------------------------------------------------------------+
// |                          Private Definitions and Macros                  |
// +--------------------------------------------------------------------------+

/**
 * @brief I2C1 timing register for 100 kHz standard mode @ 170 MHz PCLK1.
 *
 * Derived from STM32G474 reference manual standard timing:
 *   PRESC = 3 (42.5 MHz kernel), SCLDEL = 4, SDADEL = 2, SCLH = 0xC3, SCLL = 0xC7.
 * Verify exact waveform with a logic analyzer/scope during HW4 bring-up.
 */
#define BSP_I2C_TIMING_100KHZ       (0x3042C3C7UL)

/** @brief Number of SCL pulses emitted during stuck-SDA bus recovery. */
#define BSP_I2C_RECOVER_PULSES      (9U)

// +--------------------------------------------------------------------------+
// |                          Global Variable Declarations                    |
// +--------------------------------------------------------------------------+

I2C_HandleTypeDef g_bsp_i2c_handle;

// +--------------------------------------------------------------------------+
// |                          Public Functions Definitions                    |
// +--------------------------------------------------------------------------+

bms_status_t bsp_i2c_init(void)
{
    bms_status_t status = BMS_OK;

    g_bsp_i2c_handle.Instance = BMS_PIN_I2C_INSTANCE;
    g_bsp_i2c_handle.Init.Timing = BSP_I2C_TIMING_100KHZ;
    g_bsp_i2c_handle.Init.OwnAddress1 = 0U;
    g_bsp_i2c_handle.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    g_bsp_i2c_handle.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    g_bsp_i2c_handle.Init.OwnAddress2 = 0U;
    g_bsp_i2c_handle.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
    g_bsp_i2c_handle.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    g_bsp_i2c_handle.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;

    if (HAL_I2C_Init(&g_bsp_i2c_handle) != HAL_OK)
    {
        status = BMS_ERR_IO;
    }
    else if (HAL_I2CEx_ConfigAnalogFilter(&g_bsp_i2c_handle, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
    {
        status = BMS_ERR_IO;
    }
    else
    {
        /* I2C1 ready. */
    }

    return status;
}

bms_status_t bsp_i2c_probe(uint8_t addr_7bit, uint32_t timeout_ms)
{
    bms_status_t status = BMS_OK;
    uint16_t dev_addr = (uint16_t)((uint16_t)addr_7bit << 1U);

    if (HAL_I2C_IsDeviceReady(&g_bsp_i2c_handle, dev_addr, 2U, timeout_ms) != HAL_OK)
    {
        status = BMS_ERR_IO;
    }

    return status;
}

bms_status_t bsp_i2c_write_raw(uint8_t addr_7bit,
                               const uint8_t *p_data,
                               uint16_t len,
                               uint32_t timeout_ms)
{
    bms_status_t status = BMS_OK;

    if ((p_data == NULL) || (len == 0U))
    {
        status = BMS_ERR_PARAM;
    }
    else
    {
        uint16_t dev_addr = (uint16_t)((uint16_t)addr_7bit << 1U);
        /* HAL signature expects non-const pointer even for TX-only buffer. */
        if (HAL_I2C_Master_Transmit(&g_bsp_i2c_handle,
                                    dev_addr,
                                    (uint8_t *)(uintptr_t)p_data,
                                    len,
                                    timeout_ms) != HAL_OK)
        {
            status = BMS_ERR_IO;
        }
    }

    return status;
}

bms_status_t bsp_i2c_read_raw(uint8_t addr_7bit,
                              uint8_t *p_data,
                              uint16_t len,
                              uint32_t timeout_ms)
{
    bms_status_t status = BMS_OK;

    if ((p_data == NULL) || (len == 0U))
    {
        status = BMS_ERR_PARAM;
    }
    else
    {
        uint16_t dev_addr = (uint16_t)((uint16_t)addr_7bit << 1U);
        if (HAL_I2C_Master_Receive(&g_bsp_i2c_handle,
                                   dev_addr,
                                   p_data,
                                   len,
                                   timeout_ms) != HAL_OK)
        {
            status = BMS_ERR_IO;
        }
    }

    return status;
}

bms_status_t bsp_i2c_bus_recover(void)
{
    bms_status_t status = BMS_OK;
    GPIO_InitTypeDef gpio_init = {0};
    uint8_t pulse = 0U;

    (void)HAL_I2C_DeInit(&g_bsp_i2c_handle);
    __HAL_RCC_GPIOB_CLK_ENABLE();

    gpio_init.Pin = BMS_PIN_I2C_SCL_PIN | BMS_PIN_I2C_SDA_PIN;
    gpio_init.Mode = GPIO_MODE_OUTPUT_OD;
    gpio_init.Pull = GPIO_PULLUP;
    gpio_init.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(BMS_PIN_I2C_GPIO_PORT, &gpio_init);

    HAL_GPIO_WritePin(BMS_PIN_I2C_GPIO_PORT, BMS_PIN_I2C_SDA_PIN, GPIO_PIN_SET);
    for (pulse = 0U; pulse < BSP_I2C_RECOVER_PULSES; pulse++)
    {
        HAL_GPIO_WritePin(BMS_PIN_I2C_GPIO_PORT, BMS_PIN_I2C_SCL_PIN, GPIO_PIN_RESET);
        HAL_Delay(1U);
        HAL_GPIO_WritePin(BMS_PIN_I2C_GPIO_PORT, BMS_PIN_I2C_SCL_PIN, GPIO_PIN_SET);
        HAL_Delay(1U);
    }

    status = bsp_i2c_init();
    return status;
}
