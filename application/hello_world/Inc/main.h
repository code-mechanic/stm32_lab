#ifndef MAIN_H
#define MAIN_H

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

/* NUCLEO-G474RE User LED (LD2) on PA5 */
#define LD2_PIN                 GPIO_PIN_5
#define LD2_GPIO_PORT           GPIOA

/* NUCLEO-G474RE ST-Link Virtual COM Port (USART2 on PA2/PA3) */
#define VCP_UART_INSTANCE       USART2
#define VCP_UART_TX_PIN         GPIO_PIN_2
#define VCP_UART_RX_PIN         GPIO_PIN_3
#define VCP_UART_GPIO_PORT      GPIOA
#define VCP_UART_GPIO_AF        GPIO_AF7_USART2
#define VCP_UART_BAUDRATE       115200U

// +--------------------------------------------------------------------------+
// |                             Public Typedef enums                         |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                            Public Typedef structs                        |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                             Externed variables                           |
// +--------------------------------------------------------------------------+

extern UART_HandleTypeDef huart2;

// +--------------------------------------------------------------------------+
// |                            Public Inline Functions                       |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                          Public Functions Prototypes                     |
// +--------------------------------------------------------------------------+

void Error_Handler(void);

#ifdef __cplusplus
}
#endif

#endif // MAIN_H
