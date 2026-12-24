# 12V BMS Application (`application/bms`)

STM32G474RE firmware for a **4S1P LiFePO4 (12.8 V nominal, 3.2 Ah)** learning/demo Battery Management System, paired with the MCU-agnostic core library in [`library/bms/`](../../library/bms).

Full specification, hardware calculations, and execution roadmap: [`docs/app_bms/bms_12v_spec.md`](../../docs/app_bms/bms_12v_spec.md).

---

## Directory Structure

```text
stm32_lab/
├── library/bms/                 # Freestanding C99 BMS core (no HAL/libc deps)
│   ├── Inc/
│   │   ├── bms_types.h          # Status codes, fault bitmask, telemetry & config structs
│   │   ├── bms_afe_if.h         # AFE backend function-pointer interface
│   │   ├── bms_protect.h        # Protection FSM & debounce API
│   │   ├── bms_balance.h        # BQ76925-safe non-adjacent passive balancing API
│   │   ├── bms_soc.h            # Fixed-point LFP OCV lookup & Coulomb counting API
│   │   ├── bms_ntc.h            # Fixed-point 103AT-11 NTC converter API
│   │   ├── bms_crc.h            # BQ76925 CRC-8 (poly 0x07) PEC helper API
│   │   └── bms_core.h           # bms_core_init / step / clear_latched / telemetry API
│   └── Src/
│       ├── bms_protect.c        # OV/UV/OC/SC/OT/UT/open-wire protection logic
│       ├── bms_balance.c        # Odd/even alternating passive balancing
│       ├── bms_soc.c            # Integer-exact mA*ms Coulomb counter + LFP OCV LUT
│       ├── bms_ntc.c            # 103AT-11 + 10k + RTB=90 Ohm LUT converter
│       ├── bms_crc.c            # MSB-first CRC-8 implementation
│       └── bms_core.c           # Fail-safe init, cell aggregation, orchestration
└── application/bms/             # STM32G474RE firmware target
    ├── CMakeLists.txt
    ├── README.md
    ├── Inc/
    │   ├── bms_config.h         # User-editable pack, protection, shunt & timing settings
    │   ├── bms_hw_pins.h        # NUCLEO-G474RE pin mapping (I2C1, ADC1, FETs, ALERT)
    │   ├── bsp_i2c.h            # I2C1 raw Tx/Rx + bus recovery API
    │   ├── bsp_adc.h            # Calibrated 12-bit ADC1 averaging API
    │   ├── bsp_gpio.h           # Fail-safe FET outputs & ALERT EXTI API
    │   ├── main.h
    │   ├── stm32g4xx_hal_conf.h
    │   └── stm32g4xx_it.h
    └── Src/
        ├── main.c               # Clock, GPIO/UART init, non-blocking scheduler & logging
        ├── afe_mock.c           # Simulated 4S LiFePO4 backend for pre-PCB bring-up
        ├── bsp_i2c.c            # I2C1 driver
        ├── bsp_adc.c            # ADC1 driver
        ├── bsp_gpio.c           # FET GPIO & ALERT EXTI driver
        ├── stm32g4xx_hal_msp.c
        └── stm32g4xx_it.c
```

---

## Build, Flash, and Serial Monitor

Run from the root of `stm32_lab/`:

```bash
# 1. Start Docker build container (first time only: make docker_build)
make docker_start

# 2. Configure and build BMS firmware
make build APP=bms MCU=stm32g474re

# 3. Flash to NUCLEO-G474RE (host machine)
make stflash APP=bms MCU=stm32g474re

# 4. Open serial monitor (115200 8N1 on /dev/ttyACM0)
make serial
```

Expected serial output with the default mock backend (every `1 s`, `LD2` blinks):

```text
========================================
[<ms> ms] [INFO] [BMS] STM32 Lab - 4S1P LiFePO4 3.2Ah BMS (SW4)
[<ms> ms] [INFO] [CLK] SYSCLK Hz = 170000000
[<ms> ms] [INFO] [BMS] AFE backend: MOCK
========================================
[<ms> ms] [INFO] [BMS] state = 1
[<ms> ms] [INFO] [BMS] pack_mv = 13205
[<ms> ms] [INFO] [BMS] cell_min_mv = 3298
[<ms> ms] [INFO] [BMS] cell_max_mv = 3305
[<ms> ms] [INFO] [BMS] cell_delta_mv = 7
[<ms> ms] [INFO] [BMS] current_ma = 0
[<ms> ms] [INFO] [BMS] temp_deci_c = 250
[<ms> ms] [INFO] [BMS] soc_deci_pct = 573
[<ms> ms] [INFO] [BMS] bal_mask = 0x00000000
[<ms> ms] [INFO] [BMS] chg_fet = 1
[<ms> ms] [INFO] [BMS] dsg_fet = 1
[<ms> ms] [INFO] [BMS] faults = 0x00000000
```

> `state = 1` is `BMS_STATE_NORMAL`; `soc_deci_pct = 573` is `57.3%` (seeded from `3301 mV` average LFP OCV); `faults = 0x00000000` is `BMS_FAULT_NONE`.

---

## Mock AFE vs. Real BQ76925 AFE

The core library (`library/bms/`) communicates with sensing/FET hardware only through the `bms_afe_if_t` interface in `bms_afe_if.h`. Select the backend in [`Inc/bms_config.h`](./Inc/bms_config.h):

| Setting | Backend | Status | Purpose |
| :--- | :--- | :--- | :--- |
| `BMS_CFG_USE_MOCK_AFE = 1U` *(default)* | `Src/afe_mock.c` | Ready | Returns simulated resting 4S LiFePO4 readings (~3.30 V/cell, `0 mA`, `25.0 °C`) for Nucleo bring-up and algorithm testing with no PCB attached. |
| `BMS_CFG_USE_MOCK_AFE = 0U` | `drv_bq76925.c` | Planned (`SW2/SW3`) | Real TI BQ76925 driver over STM32 `I2C` + `ADC` (`VCOUT`/`VIOUT`/`VREF`/`NTC`) + `ALERT` EXTI. **Do not set to `0U` until `drv_bq76925_get_if()` is implemented**, or `bms_core_init()` will intentionally fail safe (`BMS_ERR_PARAM`). |

---

## User Configuration (`Inc/bms_config.h`)

All pack-specific parameters live in [`Inc/bms_config.h`](./Inc/bms_config.h) with detailed inline comments:

| Group | Macros | Default (4S1P LFP Demo) | When to Edit |
| :--- | :--- | :--- | :--- |
| **Backend** | `BMS_CFG_USE_MOCK_AFE` | `1U` (mock) | Flip to `0U` after implementing the BQ76925 driver |
| **Pack** | `BMS_CFG_SERIES_CELLS`, `BMS_CFG_NOMINAL_CAPACITY_MAH` | `4U`, `3200U` mAh | Changing cell count (3S–6S) or cell capacity (e.g., `6000U` for 32700) |
| **Shunt & SC** | `BMS_CFG_SHUNT_MOHM`, `BMS_CFG_SC_TRIP_MA` | `10U` mΩ, `12500` mA | Changing shunt resistor; keep `I_SC × R_shunt` on a BQ76925 `25 mV` `VITRIP` step |
| **Voltage Limits** | `BMS_CFG_CELL_{OV,UV}_{TRIP,RECOVER}_MV` | OV `3650/3450`, UV `2500/2800` mV | Switching chemistry (e.g., NMC) or matching cell datasheet |
| **Current Limits** | `BMS_CFG_{CHG,DSG}_OC_TRIP_MA` | `3000` / `8000` mA | Adjusting charge/load limits or BQ76925 gain range |
| **Temp Limits** | `BMS_CFG_{CHG,DSG}_{OT,UT}_TRIP_DECI_C` | CHG `0..45 °C`, DSG `-10..60 °C` | Matching exact cell datasheet thermal ratings |
| **Balancing** | `BMS_CFG_BALANCE_START_MV`, `BMS_CFG_BALANCE_DELTA_MV` | `3400U` mV, `25U` mV | Tuning passive balance start knee and cell-spread threshold |
| **Timing** | `BMS_CFG_STEP_PERIOD_MS`, `BMS_CFG_LOG_PERIOD_MS` | `100U` ms, `1000U` ms | Adjusting control-loop rate or serial print cadence |

---

## Coding Conventions

- **MISRA-C oriented:** Single `return` statement per function, explicit `U`/`UL` suffixes, braced control blocks, explicit `NULL`/boolean comparisons, and `(void)` casts on discarded returns.
- **Naming:** Module prefix on functions/types/globals (`bms_core_*`, `afe_mock_*`, `bms_app_*`, `BMS_CFG_*`), plus `g_` for globals, `s_` for file-scope statics, and `p_` for pointers.
