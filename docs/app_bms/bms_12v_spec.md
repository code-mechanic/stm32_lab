# 12V BMS Application Specification & Roadmap

> **Status:** Phase 0 Complete — Spec Locked (`4S1P LiFePO4, 3.2 Ah`, Learning/Demo Target)
> **Workspace:** `stm32_lab` (`MCU=stm32g474re`, `APP=bms`)
> **Primary Hardware Reference:** TI BQ76925 AFE (`SLUSAM9E`) + TI `SLUA707` reference design (Udemy Sec. 15)
> **Related Notes:** [battery_basics.md](./battery_basics.md), [Battery Management.md](./Battery%20Management.md)

---

## 1. Project Overview

Design and build a **12V-class Battery Management System (BMS)** using an **STM32G474RE** microcontroller paired with a **TI BQ76925** host-controlled Analog Front End (AFE).

### Goals

- Measure individual cell voltages, pack current, and pack/cell temperature accurately.
- Protect the pack against over-voltage (OV), under-voltage (UV), over-current (OC), short-circuit (SC), over-temperature (OT), under-temperature (UT), and open-wire faults.
- Perform passive cell balancing to keep series cells matched.
- Estimate State of Charge (SoC) using OCV initialization + Coulomb counting.
- Keep core BMS logic MCU-agnostic under `library/bms/` and STM32G474RE hardware integration under `application/bms/`, matching `stm32_lab` conventions.

---

## 2. Pack Configuration (Phase 0 — Chemistry Locked)

**Selected:** **Option A — 4S LiFePO4** (true 12V-class pack, 12.8 V nominal, 10.0 V–14.6 V operating range).

| Parameter                             | Locked Value (`4S LiFePO4`)                         | Engineering Notes                                                                                                                                                                           |
| :------------------------------------ | :-------------------------------------------------- | :------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| **Chemistry & Series Count**          | **4S LiFePO4 (LFP)**                                | 3.2 V nominal per cell; 12.8 V nominal pack                                                                                                                                                 |
| **Pack Voltage Range (Empty → Full)** | **10.0 V → 14.6 V**                                 | `2.50 V` min to `3.65 V` max per cell                                                                                                                                                       |
| **BQ76925 Supply Compatibility**      | Compatible (`4.2 V–26.4 V`)                         | Plenty of headroom above 14.6 V                                                                                                                                                             |
| **3.3 V Power Rail Note**             | **Do not rely on bare `TLV1117` (`Vin_max` ~15 V)** | 14.6 V full charge leaves only ~0.4 V margin before transients; use a buck or higher-`Vin` LDO (e.g., ≥ 20–30 V input rating) with TVS, or evaluate BQ76925 internal 3.3 V regulator budget |
| **Parallel Count & Pack Capacity**    | **`1P`, `3.2 Ah` (`40.96 Wh`)**                     | Standard `26650` LFP cell (`32700` `6 Ah` also compatible by changing `Q_nom`)                                                                                                              |
| **Continuous Charge Current**         | **`2 A`** (~0.6C)                                   | Works with a standard 5 A bench PSU; ~2 h full charge                                                                                                                                       |
| **Continuous Discharge Current**      | **`5 A`** (~1.5C)                                   | Easy with small electronic load / power resistor; ~38 min discharge                                                                                                                         |
| **OC Charge / Discharge Trip**        | **`3 A` chg / `8 A` dsg**                           | Clean margin above nominal; easy to trigger in demos                                                                                                                                        |
| **Peak / Short-Circuit Current**      | **`12.5 A` SC cutoff**                              | Lands on BQ76925 `125 mV` `VITRIP` step with `10 mΩ` shunt                                                                                                                                  |
| **Shunt Resistor**                    | **`10 mΩ`, 3 W** (metal-strip)                      | `50 mV` (`0.25 W`) at 5 A; `125 mV` (`1.56 W` momentary) at 12.5 A SC                                                                                                                       |
| **BQ76925 Analog Gain Config**        | **`REF_SEL = 1` (3.0 V), `I_GAIN = 1` (8×)**        | `VIOUT` zero = `2.0 V`, range `0.5–2.5 V` → `6.25 A` chg / `18.75 A` dsg headroom, `80 mV/A`                                                                                                |
| **AFE IC Choice**                     | `BQ76925` _(confirm stock/sourcing before PCB)_     | Host-controlled via I²C + analog `VCOUT`/`VIOUT`                                                                                                                                            |
| **MCU**                               | `STM32G474RE`                                       | Existing `stm32_lab` target                                                                                                                                                                 |

> **LiFePO4 SoC Note:** LFP has a very flat OCV curve across ~20%–80% SoC. Use OCV lookup mainly near empty/full (or after extended rest), and rely on **Coulomb counting + full-charge (100%) / UV (0%) anchoring** for day-to-day SoC accuracy.

---

## 3. Functional Requirements

### 3.1 Monitoring & Sensing

| ID           | Requirement                                             | Target / Reference                                                                               |
| :----------- | :------------------------------------------------------ | :----------------------------------------------------------------------------------------------- |
| `REQ-MON-01` | Measure each of the 4 series cell voltages (`4S`)       | Via BQ76925 `VCOUT` mux + STM32G474RE 12-bit ADC, scaled using calibrated `VREF` (1.5 V / 3.0 V) |
| `REQ-MON-02` | Measure bidirectional pack current (charge & discharge) | Low-side shunt resistor + BQ76925 current-sense amplifier (`VIOUT`) + STM32 ADC                  |
| `REQ-MON-03` | Measure pack/cell temperature                           | NTC thermistor (e.g., `P12-13-AT`) biased by BQ76925 switchable `VTB` pin + STM32 ADC            |
| `REQ-MON-04` | Support cell sense-line open-wire detection             | Periodic check via BQ76925 open-wire feature                                                     |
| `REQ-MON-05` | Periodic sampling cadence                               | `10 ms` fast fault poll (optional `ALERT` EXTI), `100 ms` full scan, `1 s` SoC/telemetry tick    |

### 3.2 Protection Faults & Baseline Thresholds

> Final numbers depend on the exact cell datasheet selected in Section 2. Values below are typical starting defaults.

| Fault                     | 4S LiFePO4 Baseline (per cell)          | Debounce / Action                            |
| :------------------------ | :-------------------------------------- | :------------------------------------------- |
| **OV (Over-Voltage)**     | Trip `3.65 V`, Recover `3.45 V`         | 1–2 s → Disable `CHG` FET                    |
| **UV (Under-Voltage)**    | Trip `2.50 V`, Recover `2.80 V`         | 1–2 s → Disable `DSG` FET                    |
| **OC Charge**             | Trip `3.0 A`, Recover `2.0 A`           | 500 ms → Disable `CHG` FET                   |
| **OC Discharge**          | Trip `8.0 A`, Recover `5.0 A`           | 500 ms → Disable `DSG` FET                   |
| **SC (Short-Circuit)**    | Trip `12.5 A` (`125 mV` across `10 mΩ`) | ~100 µs via `ALERT` → Latch off `DSG` FET    |
| **OT Charge / Discharge** | Trip `45 °C` / `60 °C`                  | 2 s + hysteresis → Disable `CHG` / both FETs |
| **UT Charge / Discharge** | Trip `0 °C` / `-10 °C`                  | 2 s + hysteresis → Disable `CHG` / both FETs |
| **Open-Wire**             | Cell sense disconnect detected          | Disable `CHG` and `DSG` FETs                 |

### 3.3 Cell Balancing

- `REQ-BAL-01`: Passive cell balancing controlled individually by host MCU via BQ76925 integrated FETs (external series resistors sized ≤ **50 mA** max per BQ76925 datasheet, or external bypass FETs if higher current is needed).
- `REQ-BAL-02`: Enable balancing only when max cell voltage exceeds **`3.40 V`** (LiFePO4 knee region — avoid balancing on the flat mid-SoC plateau), cell delta exceeds `TBD` (e.g., `20–30 mV`), and pack is charging or resting.
- `REQ-BAL-03`: Avoid balancing during active fault conditions or above balancing temperature limit.

### 3.4 State of Charge (SoC)

- `REQ-SOC-01`: Initialize SoC at boot using a chemistry-specific OCV–SoC lookup table (after resting/low-current qualification).
- `REQ-SOC-02`: Update SoC continuously via Coulomb counting (`ΔAh = I · Δt / 3600`) with zero-current deadband compensation.
- `REQ-SOC-03`: Anchor/reset SoC at full-charge termination (100%) and UV cutoff (0%).

### 3.5 Communications, Diagnostics & Power Management

- `REQ-COM-01`: I²C link between STM32G474RE and BQ76925 with timeout, error recovery, and optional packet CRC.
- `REQ-COM-02`: UART debug telemetry (reusing `library/log`) outputting cell voltages, pack V/I/T, SoC, balancing mask, and fault bitmask.
- `REQ-COM-03` _(Phase 5)_: CAN bus (`FDCAN` on STM32G474RE) status broadcast for EV-style integration.
- `REQ-COM-04` _(Phase 5)_: Optional I²C EEPROM persistence for SoC, cycle count, calibration data, and fault log.
- `REQ-PWR-01`: Regulated 3.3 V MCU rail derived safely from max pack voltage + transients (verify BQ76925 internal 3.3 V LDO current budget vs. external buck/LDO).
- `REQ-PWR-02` _(Phase 5)_: Low-power `SLEEP` mode with wake-up via `ALERT`/load connect/charger attach.

---

## 4. System Architecture

### 4.1 Hardware Block Diagram

```mermaid
flowchart LR
    PACK["4S LiFePO4 Pack (12.8V nom)"] --> FILT["RC Cell Filters + Balance R"]
    PACK --> PWR["Power Rail (TVS + LDO/Buck -> 3.3V)"]
    PACK --> SHUNT["Low-Side Shunt (Kelvin)"]
    FILT --> AFE["TI BQ76925 AFE"]
    SHUNT --> AFE
    NTC["NTC Thermistor"] --> AFE
    AFE -- "I2C (optional CRC)" --> MCU["STM32G474RE"]
    AFE -- "VCOUT / VIOUT / VREF (Analog)" --> MCU
    AFE -- "ALERT (EXTI)" --> MCU
    MCU --> FET["CHG / DSG / PRECHG MOSFETs"]
    MCU --> UART["UART Debug Log"]
    MCU -. "Phase 5" .-> CAN["FDCAN Transceiver"]
    MCU -. "Phase 5" .-> EEP["I2C EEPROM"]
```

### 4.2 Software Architecture (`stm32_lab` Layout)

```text
stm32_lab/
├── library/
│   └── bms/                 # Freestanding C99 BMS core (no HAL/MCU dependency)
│       ├── Inc/             # bms_types.h, bms_afe_if.h, bms_soc.h, bms_protect.h, bms_balance.h
│       └── Src/             # Coulomb counter + OCV table, fault FSM, balancing logic
└── application/
    └── bms/                 # STM32G474RE firmware (make build APP=bms MCU=stm32g474re)
        ├── CMakeLists.txt
        ├── Inc/             # main.h, bms_config.h, stm32g4xx_hal_conf.h, stm32g4xx_it.h
        └── Src/             # main.c, bsp_i2c.c, bsp_adc.c, bsp_uart.c, drv_bq76925.c, afe_mock.c, drv_ntc.c
```

- **Decoupled AFE Interface (`bms_afe_if`):** Allows switching between `afe_mock.c` (early Nucleo development without PCB) and `drv_bq76925.c` (real hardware).
- **Host Testability:** Core algorithms in `library/bms/` remain free of STM32 HAL headers, matching `library/log/` and `library/crypto/`.

---

## 5. Dual-Track Execution Roadmap

### Phase 0 — Spec & Course Notes

- [x] Lock cell chemistry and series count (**4S LiFePO4**, 12.8 V nom).
- [x] Lock pack capacity (`3.2 Ah`), continuous/peak charge & discharge current (`2 A / 5 A`), OC (`3 A / 8 A`), SC cutoff (`12.5 A`), and `10 mΩ`, 3 W shunt (Section 2).
- [ ] Confirm BQ76925 availability/sourcing before PCB layout.
- [ ] Fill remaining sections in [Battery Management.md](./Battery%20Management.md): Temperature Monitoring (Udemy Sec. 5), Coulomb Counting (Sec. 6), Power Management (Sec. 14), and 12V BMS Design (Sec. 15).

### Hardware Track

- [x] **HW1 — Calculations & Block Diagram:** Completed in [bms_hw1_design.md](./bms_hw1_design.md) (`RIN = 47 Ω / 0.25 W`, `CIN = 1 µF`, `10 mΩ / 3 W` Kelvin shunt, `100 Ω / 0.1 µF` sense filter, `103AT-11` NTC divider, `>24 V` 3.3 V buck + TVS, `≥30 V` back-to-back FETs).
- [ ] **HW2 — Safe Bench Rig:** Resistor-ladder cell simulator (equal series resistors powered by current-limited bench PSU + imbalance jumper), inline fuse, dummy load, SWD + UART headers.
- [ ] **HW3 — Schematic & PCB (KiCad):** Consider a Nucleo-G474RE AFE breakout shield first; separate power ground (`BATT-`/`PACK-`) and analog/MCU ground (star tie at shunt Kelvin point); add test points (`VCOUT`, `VIOUT`, `VREF`, `ALERT`, `SDA`/`SCL`), TVS/reverse-polarity protection, and status LEDs.
- [ ] **HW4 — Board Bring-Up:** Unpowered short check → current-limited PSU → verify `3.3 V` / `VREF` / quiescent current → confirm I²C ACK → verify `VCOUT`/`VIOUT` accuracy against DMM.

### Software Track

- [x] **SW1 — Scaffold & Logging:** Create `library/bms/` and `application/bms/` following `application/hello_world/`, link `lib_log` + `lib_bms`, verify `make build APP=bms MCU=stm32g474re`. _(Run `make stflash APP=bms` and `make serial` on Nucleo hardware to complete bench check.)_
- [x] **SW2 — HAL Peripheral Drivers:** Enabled `ADC`, `I2C`, and `IWDG` in HAL config; added `bms_hw_pins.h` (NUCLEO-G474RE Arduino headers), `bsp_i2c` (100 kHz raw Tx/Rx + 9-clock bus recovery), `bsp_adc` (calibrated 12-bit + averaging + `247.5`-cycle settle), `bsp_gpio` (fail-safe FET outputs + `ALERT` `EXTI10` ISR), plus freestanding `bms_ntc` (`103AT-11` LUT incl. `RTB=90 Ω`) and `bms_crc` (CRC-8 poly `0x07`). Verified via host unit tests and ARM build.
- [ ] **SW3 — AFE Interface & Drivers:** Implement `bms_afe_if`, `afe_mock.c`, and `drv_bq76925.c` (init, `VREF` gain/offset calibration, cell mux scan, current gain, open-wire check, OC threshold config).
- [x] **SW4 — Core BMS Logic (`library/bms`):** Implemented `bms_protect` (OV/UV/OC/SC/OT/UT/open-wire with debounce, hysteresis & SC latch), `bms_balance` (BQ76925-safe odd/even non-adjacent balancing), and `bms_soc` (fixed-point LFP OCV lookup + `mA·ms` Coulomb counting + deadband/anchors). Verified via strict host unit tests (`-Wall -Wextra -Werror -Wconversion`) and ARM build. *(NTC Beta/LUT conversion connects in SW2/SW3 with ADC driver.)*
- [ ] **SW5 — EV Extensions:** Structured UART telemetry (CSV/CLI), `FDCAN` broadcast, optional I²C EEPROM storage, and low-power `SLEEP`/wake-up.

### Integration & Validation

- [ ] Test every fault (OV, UV, OC, SC, OT, UT, open-wire) on the **bench PSU + resistor ladder** first.
- [ ] Move to **real cells** only with an inline fuse and current-limited charger; verify DMM accuracy, SoC drift, balancing resistor temperature, FET cutoff, and watchdog recovery.

---

## 6. Non-Functional & Safety Rules

1. **Bench Safety First:** Never short real Li-ion/LiFePO4 cells during bring-up. Always validate protection logic on a current-limited power supply and resistor ladder first.
2. **Fail-Safe Default State:** `CHG_EN` and `DSG_EN` default **OFF** at reset until `INIT` self-checks pass and all cell/current/temp readings are valid.
3. **Deterministic Timing:** Use hardware timer ticks and watchdogs (`IWDG`); avoid unbounded waits inside I²C/ADC calls.
4. **Configuration Driven:** Keep all chemistry thresholds, shunt values, and debounce times centralized in `bms_config.h`.
