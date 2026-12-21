#ifndef STM32G4XX_IT_H
#define STM32G4XX_IT_H

#ifdef __cplusplus
extern "C" {
#endif

// +--------------------------------------------------------------------------+
// |                                  Includes                                |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                         Public Definitions and Macros                    |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                             Public Typedef enums                         |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                            Public Typedef structs                        |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                             Externed variables                           |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                            Public Inline Functions                       |
// +--------------------------------------------------------------------------+

// +--------------------------------------------------------------------------+
// |                          Public Functions Prototypes                     |
// +--------------------------------------------------------------------------+

/** @brief Handles Non-Maskable Interrupt (NMI). */
void NMI_Handler(void);

/** @brief Handles unrecoverable HardFault exceptions. */
void HardFault_Handler(void);

/** @brief Handles Memory Management (MPU) faults. */
void MemManage_Handler(void);

/** @brief Handles prefetch and memory access BusFaults. */
void BusFault_Handler(void);

/** @brief Handles undefined instruction / unaligned / division UsageFaults. */
void UsageFault_Handler(void);

/** @brief Handles Supervisor Call (SVC instruction; used by RTOS/syscalls). */
void SVC_Handler(void);

/** @brief Handles Debug Monitor exceptions. */
void DebugMon_Handler(void);

/** @brief Handles Pendable System Service request (used for RTOS context switch). */
void PendSV_Handler(void);

/** @brief Handles System Tick timer (1 ms HAL timebase via HAL_IncTick()). */
void SysTick_Handler(void);

#ifdef __cplusplus
}
#endif

#endif // STM32G4XX_IT_H
