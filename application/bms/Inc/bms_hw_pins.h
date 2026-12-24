/**
 * @file    bms_hw_pins.h
 * @brief   NUCLEO-G474RE pin mapping for BMS peripherals (SW2/SW3).
 *
 * All analog channels are routed to ADC1 (Arduino A0/A1/A3/A5) and I2C1 sits
 * on the standard Arduino D15/D14 pins.
 */

#ifndef BMS_HW_PINS_H
#define BMS_HW_PINS_H

#ifdef __cplusplus
extern "C" {
#endif

// +--------------------------------------------------------------------------+
// |                                  Includes                                |
// +--------------------------------------------------------------------------+

#include "stm32g4xx_hal.h"

// +--------------------------------------------------------------------------+
// |                         Public Definitions and Macros                    |
// +--------------------------------------------------------------------------+

/* I2C1: TI BQ76925 host bus (PB8 = SCL / D15, PB9 = SDA / D14) */
#define BMS_PIN_I2C_INSTANCE        I2C1
#define BMS_PIN_I2C_GPIO_PORT       GPIOB
#define BMS_PIN_I2C_SCL_PIN         GPIO_PIN_8
#define BMS_PIN_I2C_SDA_PIN         GPIO_PIN_9
#define BMS_PIN_I2C_GPIO_AF         GPIO_AF4_I2C1

/* ADC1: BQ76925 analog outputs + 103AT-11 NTC divider */
#define BMS_PIN_ADC_INSTANCE        ADC1
#define BMS_PIN_VCOUT_PORT          GPIOA
#define BMS_PIN_VCOUT_PIN           GPIO_PIN_0      /* ADC1_IN1  (Arduino A0) */
#define BMS_PIN_VCOUT_CHANNEL       ADC_CHANNEL_1

#define BMS_PIN_VIOUT_PORT          GPIOA
#define BMS_PIN_VIOUT_PIN           GPIO_PIN_1      /* ADC1_IN2  (Arduino A1) */
#define BMS_PIN_VIOUT_CHANNEL       ADC_CHANNEL_2

#define BMS_PIN_VREF_PORT           GPIOB
#define BMS_PIN_VREF_PIN            GPIO_PIN_0      /* ADC1_IN15 (Arduino A3) */
#define BMS_PIN_VREF_CHANNEL        ADC_CHANNEL_15

#define BMS_PIN_NTC_PORT            GPIOC
#define BMS_PIN_NTC_PIN             GPIO_PIN_0      /* ADC1_IN6  (Arduino A5) */
#define BMS_PIN_NTC_CHANNEL         ADC_CHANNEL_6

/* Protection FET control outputs (active HIGH; fail-safe LOW at reset) */
#define BMS_PIN_FET_GPIO_PORT       GPIOC
#define BMS_PIN_CHG_EN_PIN          GPIO_PIN_7
#define BMS_PIN_DSG_EN_PIN          GPIO_PIN_8
#define BMS_PIN_PRECHG_EN_PIN       GPIO_PIN_9

/* BQ76925 open-drain active-LOW ALERT interrupt (PB10 -> EXTI15_10) */
#define BMS_PIN_ALERT_PORT          GPIOB
#define BMS_PIN_ALERT_PIN           GPIO_PIN_10
#define BMS_PIN_ALERT_IRQn          EXTI15_10_IRQn

#ifdef __cplusplus
}
#endif

#endif // BMS_HW_PINS_H
