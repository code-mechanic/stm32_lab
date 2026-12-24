/**
 * @file    bsp_gpio.h
 * @brief   FET control outputs (fail-safe OFF) and BQ76925 ALERT EXTI handler.
 */

#ifndef BSP_GPIO_H
#define BSP_GPIO_H

#ifdef __cplusplus
extern "C" {
#endif

// +--------------------------------------------------------------------------+
// |                                  Includes                                |
// +--------------------------------------------------------------------------+

#include <stdbool.h>
#include <stdint.h>

// +--------------------------------------------------------------------------+
// |                          Public Functions Prototypes                     |
// +--------------------------------------------------------------------------+

/** @brief Initialize CHG/DSG/PRECHG outputs (forced LOW/OFF) and ALERT EXTI. */
void bsp_gpio_init(void);

/** @brief Drive CHG_EN and DSG_EN protection FET control outputs. */
void bsp_gpio_set_fets(bool chg_on, bool dsg_on);

/** @brief Drive optional PRECHG_EN output. */
void bsp_gpio_set_precharge(bool on);

/** @brief Check whether ALERT falling-edge interrupt has been latched. */
bool bsp_gpio_alert_pending(void);

/** @brief Clear latched ALERT interrupt flag. */
void bsp_gpio_alert_clear(void);

/** @brief Called from EXTI15_10_IRQHandler / HAL_GPIO_EXTI_Callback. */
void bsp_gpio_alert_isr(void);

#ifdef __cplusplus
}
#endif

#endif // BSP_GPIO_H
