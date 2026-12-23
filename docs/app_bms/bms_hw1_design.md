# HW1 — 4S1P LiFePO4 (3.2 Ah) + BQ76925 Circuit Calculations & Preliminary BOM

> **Target Pack:** `4S1P LiFePO4` (`12.8 V` nom, `10.0–14.6 V`), `3.2 Ah` (`40.96 Wh`), `2 A` chg / `5 A` dsg, `3 A` OC-chg / `8 A` OC-dsg, `12.5 A` SC
> **Primary References:** TI BQ76925 (`SLUSAM9E`), TI `SLUA707` (Udemy Sec. 15), `103AT-11` Thermistor (Udemy Sec. 5)
> **Related Spec:** [bms_12v_spec.md](./bms_12v_spec.md)

---

## 1. Cell Input Filter, Balancing & Unused Pins (`VC0`–`VC6`)

### 1.1 Balancing Resistor & Input RC Filter

Per BQ76925 datasheet (`SLUSAM9E`), **two** external series input resistors (`RIN`) sit in series with the internal balancing FET, and the max balancing current is **`50 mA` per cell**:

$$R_{\text{IN,min}} = 0.5 \times \frac{V_{\text{cell,max}}}{I_{\text{bal,max}}} = 0.5 \times \frac{3.65\text{ V}}{0.050\text{ A}} = 36.5\text{ }\Omega$$

- **Selected `RIN`:** **`47 Ω`, 1%, `0.25 W`** (matches `SLUA707` reference design)
  - Worst-case balancing current at `3.65 V` (ignoring internal FET `RDS(on)`):
    `I_bal,max = 3.65 V / (2 × 47 Ω) = 38.8 mA` (< `50 mA` limit)
  - Power dissipation per `47 Ω` resistor:
    `P_res = (0.0388 A)² × 47 Ω = 70.9 mW` (>3.5× thermal margin with `0.25 W`)
  - Approximate balance time for `100 mAh` mismatch: `~2.6 hours`
- **Selected `CIN`:** **`1 µF`, 16 V X7R** (matches `SLUA707`)
  - Low-pass cutoff frequency: `f_c = 1 / (2π × 47 Ω × 1 µF) ≈ 3.39 kHz`

> **Important vs. generic study notes:** Do **not** use `RIN = 1 kΩ` if using BQ76925's **internal** balancing FETs — `1 kΩ` limits balancing current to `3.65 V / 2 kΩ ≈ 1.8 mA`.

> **Firmware rule (hardware constraint):** BQ76925 hardware **blocks two adjacent balancing FETs** from turning on simultaneously (both turn off). In `SW4`, balance non-adjacent cells (odd/even passes).

### 1.2 4-Series (`4S`) Unused Pin Tie-Off (`VC5`, `VC6`)

From **Table 1** of `SLUSAM9E`, you have two valid options for 4 cells:

1. **Standard:** Short `VC5` and `VC6` to `VC4`; measure cells 1–4 on `(VC1-VC0)` .. `(VC4-VC3)`.
   - _Constraint:_ `BAT` pin must stay within **`240 mV`** of `VC4` — minimize `RBAT` and use a low-`Vf` Schottky diode for `DBAT`.
2. **Alternate (Recommended if `DBAT` drops > 240 mV):** Short `VC5` to `VC4` and wire the **4th (top) cell to `(VC6 - VC5)`**.
   - _Benefit:_ Allows up to **`1.2 V`** drop between `BAT` and `VC6`.

---

## 2. Current-Sense Shunt & Filter (`SENSEN`, `SENSEP`)

### 2.1 Shunt Resistor Selection

- **Selected `R_shunt`:** **`10 mΩ`, `3 W`, 1%**, low-TCR (`≤ 50–75 ppm/°C`) metal-strip resistor with **4-terminal Kelvin layout**.

| Operating Point      | Current      | `V_shunt = I × 10 mΩ` | `P = I² × 10 mΩ`     | Note                            |
| :------------------- | :----------- | :-------------------- | :------------------- | :------------------------------ |
| Nominal Charge       | `2.0 A`      | `20 mV`               | `0.04 W`             | Negligible heating              |
| OC Charge Trip       | `3.0 A`      | `30 mV`               | `0.09 W`             | Software fault                  |
| Nominal Discharge    | `5.0 A`      | `50 mV`               | `0.25 W`             | Runs cool on `3 W` part         |
| OC Discharge Trip    | `8.0 A`      | `80 mV`               | `0.64 W`             | Software fault                  |
| **SC Hardware Trip** | **`12.5 A`** | **`125 mV`**          | `1.56 W` _(~100 µs)_ | **Exact BQ76925 `VITRIP` step** |

### 2.2 BQ76925 Analog Front-End Settings

- **`REF_SEL = 1`** → `VREF = 3.0 V` (good match to STM32G474RE `3.3 V` ADC)
- **`I_GAIN = 1`** → Gain = `8×`, zero-current `VIOUT = 2.0 V`, output range `0.5 V–2.5 V`
  - Charge side headroom (`0.5 V`): `0.5 V / 8 = 62.5 mV` → **`6.25 A` max**
  - Discharge side headroom (`1.5 V`): `1.5 V / 8 = 187.5 mV` → **`18.75 A` max**
  - Sensitivity: **`80 mV / A`** (`~99 counts / A`, i.e., **~`10 mA / LSB`** on 12-bit ADC @ `3.3 V` before oversampling)
- **`I_THRESH`:** **`125 mV`** (`12.5 A` SC comparator trip, ~`100 µs` response on `ALERT`)

### 2.3 Sense Input RC Filter

- **`RSENSEP`, `RSENSEN`:** **`100 Ω`, 1%** (Kelvin traces directly from shunt pads)
- **`CSENSE` (differential across `SENSEP–SENSEN`):** **`0.1 µF`, X7R**
  - Differential cutoff: `f_c = 1 / (2π × 200 Ω × 0.1 µF) ≈ 7.96 kHz` (fast enough for `100 µs` SC response while rejecting high-frequency switching noise)
- Optional common-mode caps (`SENSEP→GND`, `SENSEN→GND`): **`0.1 µF`** (or `10 nF` matched).

---

## 3. Temperature Sensing (`VTB` + `103AT-11` NTC)

- **Selected NTC:** **`103AT-11`** (`R25 = 10.0 kΩ ± 1%`, `B = 3435 K ± 1%`) from Udemy Sec. 5
- **Topology:** `VTB` → `R_pu (10 kΩ, 1%)` → ADC node (`+ 100 nF` to GND) → `NTC` → `GND`
- **BQ76925 `VTB` constraint:** internal switch `RDS(on)` = **`90 Ω` typ** (`130 Ω` max), **`I_TB,max = 1 mA`**.

| Temp (`°C`)        | `R_NTC` (`Ω`) | Divider Current (`mA`) | `V_ADC` (`V`, incl. `90 Ω` `RTB`) | 12-bit ADC Counts (@ `3.3 V`) |
| :----------------- | :------------ | :--------------------- | :-------------------------------- | :---------------------------- |
| `0 °C` _(UT chg)_  | `28,704`      | `0.085`                | `2.442 V`                         | `3030`                        |
| `25 °C` _(nom)_    | `10,000`      | `0.164`                | `1.643 V`                         | `2038`                        |
| `45 °C` _(OT chg)_ | `4,847`       | `0.221`                | `1.071 V`                         | `1329`                        |
| `60 °C` _(OT dsg)_ | `2,981`       | `0.252`                | `0.753 V`                         | `934`                         |

Peak current at `60 °C` is `0.252 mA` (**~4× margin** below `1 mA`). Compensate `RTB = 90 Ω` in the firmware Steinhart-Hart / Beta lookup table for best accuracy.

---

## 4. Power Rail (`10.0–14.6 V` → `3.3 V`)

- **BQ76925 `V3P3` limit:** internal LDO supplies only **`4 mA` max** — **insufficient** for STM32G474RE (~20–40 mA active at 170 MHz).
- **Avoid bare `TLV1117`:** `Vin_max ≈ 15 V` leaves only `0.4 V` margin above `14.6 V` full charge.
- **Recommended architecture:**
  - **Input protection:** `10 A`–`15 A` DC fuse (≥ 24 V rating) + reverse-polarity protection + **`SMBJ18A` or `SMBJ22A` TVS** diode on `PACK+`
  - **3.3 V rail:** External **synchronous buck regulator** rated `Vin ≥ 24–36 V`, `I_out ≥ 300–500 mA` (runs cool compared to a linear bypass transistor, which would dissipate `(14.6 − 3.3) × 40 mA ≈ 0.45 W`)
  - _Alternative (matches `SLUA707`):_ Use BQ76925 `VCTL` + external NPN/FET bypass regulator if you want minimal BOM/EMI on a low-clock MCU.

---

## 5. Low-Side Protection MOSFETs (`CHG` & `DSG`)

- **Configuration:** Back-to-back N-channel MOSFETs in the low-side (`BATT-` ↔ `PACK-`) path.
- **Ratings:** `V_DS ≥ 30 V` (≥ 2× `14.6 V`), `R_DS(on) ≤ 8–10 mΩ` at drive `V_GS`, `I_D ≥ 20 A`.
- **Conduction loss estimate (`R_DS(on) = 8 mΩ`):**
  - At `5 A` continuous: `0.20 W` per FET (`0.40 W` pair) — no heatsink required.
  - At `8 A` OC: `0.51 W` per FET (`1.02 W` pair).
- **Gate drive note:** STM32G474RE GPIOs are **`3.3 V`**. Either:
  - Select true **logic-level MOSFETs** specified at `V_GS = 2.5–3.3 V`, **OR**
  - _(Recommended)_ Use a simple NPN/PNP level-shifter or low-side gate driver supplied from `PACK+` (`10–14.6 V`) for crisp full enhancement of standard `10 V` MOSFETs.
- **Fail-safe parts:** `100 kΩ` gate-to-source pull-down on each FET (keeps FETs **OFF** during MCU reset/boot) + `10–22 Ω` series gate resistor.

---

## 6. Decoupling, Pull-Ups & Preliminary BOM Summary

| Block                  | Component                | Suggested Spec / Value                                                  | Qty   |
| :--------------------- | :----------------------- | :---------------------------------------------------------------------- | :---- |
| AFE IC                 | `TI BQ76925`             | 20-TSSOP (`PW`) or 24-VQFN — **verify stock first**                     | 1     |
| Cell Filters & Balance | `RIN`                    | `47 Ω`, 1%, `0.25 W`                                                    | 5     |
| Cell Filters           | `CIN`                    | `1 µF`, 16 V, X7R                                                       | 4–5   |
| Current Shunt          | `R_shunt`                | `10 mΩ`, 1%, `3 W`, metal-strip, Kelvin                                 | 1     |
| Shunt RC Filter        | `RSENSEP/N`, `CSENSE`    | `100 Ω` 1% (×2), `0.1 µF` X7R (×1–3)                                    | 1 set |
| Thermistor             | `NTC` + `R_pu` + `C_ntc` | `103AT-11` (`10 kΩ`, `B=3435`), `10 kΩ` 1%, `0.1 µF`                    | 1 set |
| I²C & Alert Pull-Ups   | `R_sda/R_scl`, `R_alert` | `4.7 kΩ` (×2), `10 kΩ` (×1) to `3.3 V`                                  | 3     |
| AFE Bypass Caps        | `CV3P3`, `CREF`, `COUT`  | `0.1 µF–1 µF` ceramic close to pins (match `SLUA707`)                   | 4     |
| Power Protection       | Fuse + TVS               | `10 A`–`15 A` DC fuse (≥ 24 V) + `SMBJ18A`/`22A`                        | 1 set |
| 3.3 V Buck             | `U_buck`                 | `Vin ≥ 24–36 V`, `Vout = 3.3 V`, `≥ 300 mA`                             | 1     |
| Protection FETs        | `Q_CHG`, `Q_DSG`         | N-CH `V_DS ≥ 30 V`, `R_DS(on) ≤ 10 mΩ` + `100 kΩ` PD + `10–22 Ω` gate R | 2     |

---

## 7. Next Hardware Step (`HW2` / `HW3`)

1. **Confirm BQ76925 availability** before locking KiCad footprints.
2. Build **HW2 safe bench rig** (4× `1 kΩ` series resistor ladder powered by a current-limited `12.8–14.6 V` PSU + imbalance pot/jumper + inline fuse).
3. Capture **HW3 schematic** as a **Nucleo-G474RE AFE shield/breakout** first — verify `VCOUT`/`VIOUT`/`VREF`/`ALERT` on real hardware before building an all-in-one integrated PCB.
