# Battery Management System

## Table of Contents

- [Voltage Monitoring](#voltage-monitoring)
  - [Parameters to be measured](#parameters-to-be-measured)
  - [Hardware connection example](#hardware-connection-example)
  - [Functionalities of RC](#functionalities-of-rc)
  - [Calculation of R and C](#calculation-of-r-and-c)
- [Current Monitoring](#current-monitoring)
  - [Parameters to be measured](#parameters-to-be-measured-1)
  - [Current sense Resistor Technique](#current-sense-resistor-technique)
    - [Current sense Resistor calculation](#current-sense-resistor-calculation)
    - [Another Calculation example](#another-calculation-example)
    - [Current sense Resistor with External amplfier](#current-sense-resistor-with-external-amplfier)
    - [Another Calculation example](#another-calculation-example-1)
  - [Current sensing with Hall effect sensor](#current-sensing-with-hall-effect-sensor)
- [Temperature Monitoring](#temperature-monitoring)
- [Columb Counting](#columb-counting)
- [Cell balancing](#cell-balancing)
  - [Why Cell Balancing Matters](#why-cell-balancing-matters)
  - [Passive Cell Balancing](#passive-cell-balancing)
  - [Active Cell Balancing](#active-cell-balancing)

## Passive cell balancing

### Working Principle

Series-connected lithium-ion cells drift out of balance across charge/discharge cycles. Passive balancing equalizes them by bleeding excess charge from higher-voltage cells as heat through shunt resistors, gated by MOSFET switches controlled by the BMS firmware algorithm.

### Hardware Topology

Each cell tap (`C10`–`C6`, routed to sense pins `VC10`–`VC6`) uses a per-cell bleed branch:

- **Bleed path:** Series balance resistor (`R29` = 33 Ω in the top cell) and N-channel MOSFET (`DMN2004K`, e.g., `Q14`–`Q11`)
- **Sense/protection network:** Input filter resistors (1 kΩ), decoupling capacitors (`100 nF`), bias/pull network (`10 kΩ`), and clamp/zener diodes (`5.6 V`, plus `1N4148W` on `VC10X`)

![Passive cell balance](./image/passive_cell_balance_circuit.png)

### Sizing Balancing Current

- **Gross balancing (higher current):** Needed when cells in a pack have wide capacity/state mismatches.
- **Maintenance balancing (lower current):** Sufficient for well-matched cells to trim minor drift.

### Calculation Example

Using $V_{\text{max}} = 4.2\text{ V}$ and $R_{\text{bal}} = 33\ \Omega$:
$$I_{\text{bal}} = \frac{4.2}{33} \approx 0.127\text{ A}, \qquad P_R = I_{\text{bal}}^2 R_{\text{bal}} \approx 0.535\text{ W}$$
_(Note: In a real design, factor in MOSFET $R_{\text{DS(on)}}$ and pack thermal derating rather than assuming worst-case continuous duty on all channels simultaneously.)\_

### Assignment Check (Max $I_{\text{bal}} = 200\text{ mA}$)

- **Minimum resistor (at 4.2 V):** $R_{\min} = \frac{4.2\text{ V}}{0.200\text{ A}} = 21\ \Omega$ (pick the next standard value $\ge 21\ \Omega$, e.g., **22 Ω** or **24 Ω**; with **22 Ω**, $I \approx 0.191\text{ A}$ and $P_R \approx 0.80\text{ W}$).
- **Resistor power rating:** Size well above $P_R$ (e.g., 1–2 W pulse/SMD power rating or duty-cycled PWM) so board temperature stays controlled.
- **Alternative MOSFET (not `DMN2004K`):** Choose an N-channel MOSFET with $V_{\text{DSS}} \ge 20\text{–}30\text{ V}$ (for single-cell Vds margin plus switching transients), low $R_{\text{DS(on)}}$ at your gate drive voltage, and adequate $P_D$—for example, **BSS138** (small-signal/low-duty), **2N7002** (if duty/current fits), or a compact logic-level N-FET like **IRLML2502** / **DMG2302U** depending on your board's thermal budget.

### Zener Diode and Voltage Divider at the MOSFET Gate

Looking at the schematic the **5.6 V Zener diode** (`D16`, `D15`, ...) and the **1 kΩ / 10 kΩ resistors** (`R46`, `R45`, `R62`) are **not** a classic DC gate-bias divider sitting on the MOSFET gate—they sit on the **cell-sense / balance-tap rail** (`VC10`–`VC6`), with the MOSFET gate (`Q14`–`Q11`) driven separately from the MCU/AFE balance control line.

- **5.6 V Zener Diode (`D16`):** Acts as a **voltage clamp / transient suppressor** across the sense/tap node relative to the lower rail. If inductive wiring bounce, hot-plugging, load dumps, or a misbehaving switch spikes the tap above 5.6 V, the Zener conducts to clip the excursion and protect downstream sense/AFE pins and MOSFET junctions.
- **1 kΩ Input Resistors (`R46`, `R45`) + 100 nF Capacitor (`C31`):** Form an **RC low-pass filter and current limiter** on the voltage-sense line (`VC10`/`VC9`), filtering high-frequency switching noise and limiting fault/Zener current into the sense path.
- **10 kΩ Resistor (`R62`) & `1N4148W` Diode (`D3`):** Provide a controlled bleed/bias path and isolation/steering on the sense/tap network (for example, keeping a deterministic reference/discharge path on the filtered node rather than leaving it floating during open-tap states).
- **If you _do_ use a true gate-drive divider / Zener on a discrete N-FET:**
  - A **gate-to-source resistor** (`R_gs`, typically 10 kΩ–100 kΩ) holds $V_{\text{GS}} \approx 0\text{ V}$ (off) during MCU reset or high-Z states so cells are not accidentally bled down.
  - A **series gate resistor** (`R_g`) damps ringing and limits gate-driver peak current.
  - A **gate Zener** (e.g., 10 V–15 V, chosen strictly above your intended $V_{\text{GS(on)}}$ and below $V_{\text{GS(max)}}$) protects against $C_{\text{gd}}$ (Miller) coupling spikes during fast switching.

### How to Choose the Balancing Resistor for 3.2 V LiFePO₄ (3.2 Ah, 26650)

For a **3.2 V LiFePO₄** cell (typically **3.60 V–3.65 V** top-of-charge / balancing threshold, **~2.5 V** cutoff), passive balancing is almost always **top-of-charge (bleed) balancing** rather than continuous full-range equalization, because LiFePO₄ has a very flat OCV curve between ~3.2 V and 3.35 V.

#### Step-by-Step Sizing Method

1. **Pick the target balance current ($I_{\text{bal}}$) from mismatch vs. thermal budget:**
   - **Maintenance / matched 26650 cells:** ~50–150 mA (fine for minor self-discharge drift).
   - **Gross / mismatched pack:** Higher current helps, _but_ resistor heat scales as $I^2 R$, so PCB copper area and duty cycle usually cap passive current long before the cell cares.
2. **Compute the resistance at the balance voltage ($V_{\text{bal}}$):**
   $$R_{\text{bal}} = \frac{V_{\text{bal}} - V_{\text{drop}}}{I_{\text{bal}}}$$
   (For a quick first pass using $V_{\text{bal}} = 3.65\text{ V}$ and neglecting MOSFET $R_{\text{DS(on)}}$, $R_{\text{bal}} \approx 3.65 / I_{\text{bal}}$.)
3. **Compute resistor dissipation and apply duty-cycle derating:**
   $$P_{\text{avg}} = I_{\text{bal}}^2 \cdot R_{\text{bal}} \cdot D$$
   where $D$ is the fraction of time the FET is ON (accounting for AFE/MCU scan windows and thermal throttling).
4. **Check thermal rise & pack-level impact:**
   - On a 3.2 Ah cell, even a 100 mA bleed only removes 0.1 Ah/h—so passive resistors are for trimming the last few percent at charge termination, not rescuing severely mismatched cells.
   - Keep bleed resistors physically spaced from NTC thermistors and cell-sense traces so local heating doesn't skew temperature or OCV readings.

#### Quick Reference Table (at $V_{\text{bal}} = 3.65\text{ V}$, Idealized $R_{\text{DS(on)}} \approx 0$)

| Target $I_{\text{bal}}$ | Ideal $R_{\text{bal}}$ | Nearest E24 Resistor | Continuous $P_R$ (100% duty) | $P_R$ at 50% duty |
| :---------------------- | :--------------------: | :------------------: | :--------------------------: | :---------------: |
| **50 mA**               |         73.0 Ω         |         75 Ω         |           ~0.18 W            |      ~0.09 W      |
| **100 mA**              |         36.5 Ω         |         36 Ω         |           ~0.37 W            |      ~0.18 W      |
| **150 mA**              |         24.3 Ω         |         24 Ω         |           ~0.55 W            |      ~0.27 W      |
| **200 mA**              |        18.25 Ω         |         18 Ω         |           ~0.74 W            |      ~0.37 W      |

#### Practical Firmware & Hardware Gotchas

- **Sense-wire IR drop:** Bleed current flowing through long sense harnesses creates a voltage offset on `VCx`; pause or compensate balancing during precision OCV/balancing-decision measurements.
- **Component ratings:** If using SMD resistors, derate for ambient enclosure temperature (especially in non-AC/high-ambient enclosures) and verify pulse/surge ratings; verify the MOSFET stays safely within its SOA and $V_{\text{GS(th)}}$ margins at 3.65 V (or use an AFE with integrated internal FETs if your cell count allows).

## Voltage Monitoring

- The differential voltage of all cells in series combination are required to be measured

### Parameters to be measured

- Over voltage fault sensing
- Under voltage fault sensing
- Balancing algorithm
- State of Charge estimation of battery

### Hardware connection example

![Voltage monitoring hardware](./image/voltage_monitor_hw_ex.png)

### Functionalities of RC

- The Resistor protects IC inputs from inrush currents during Hot Plug-in.
- The Resistor and Capacitor works as High frequency noise attenuators / Low pass filter on the IC inputs
- RC components are as close to the IC for its optimal performance

### Calculation of R and C

- Formula

$$f_c = \frac{1}{2 \pi R C}$$

Where:

- $f_c$ is the cutoff frequency in Hertz (Hz)
- $R$ is the resistance in Ohms ($\Omega$)
- $C$ is the capacitance in Farads (F)

Using the values $R = 1k\Omega$ and $C = 0.1\mu F$:

$$f_c = \frac{1}{2 \pi \times 1000 \times 0.0000001}$$
$$f_c \approx 1591 \text{ Hz}$$

- This means any noise above ~1.5 kHz will be heavily attenuated, keeping your ADC measurements perfect.
- Because the Battery Monitor IC measures the differential voltage across each individual cell (which only ranges from about 2.5V to 4.2V) R and C are selected based on industry standard baseline for cell voltage sensing lines.
- The RC circuit creates a time delay known as the RC Time Constant ($\tau = R \times C$). When developing low-level drivers (LLDs) for the ADC module, the sample-and-hold window (acquisition time) configured in the MCU registers must be long enough to allow this RC circuit to fully settle. So 1us to 5us is recommened for above calculation.

## Current Monitoring

### Parameters to be measured

- Over current fault detection
- Short Circuit fault detection
- State of charge estimation

Two techniques for measuring the current

- Current sense resistor method
- Hall effect current sensing method

### Current sense Resistor Technique

- A low resistance value and high wattage resistor is placed in the series of pack current line
- Voltage measured across the resistor is sensed and amplified and later goes into the ADC of MCU
- Amplification can be external or internal in the controller

#### Current sense Resistor calculation

![current sense resitor hardware](./image/current_sense_resitor_hardware.png)

**The Shunt Resistor (R1) Calculations**

- **Resistance:** The chosen resistance is 10 mΩ ($0.01\Omega$).
- **Voltage Drop:** Using Ohm's Law ($V = I \times R$), when a continuous pack current of 10A flows through R1, it generates a differential voltage of 0.1V (100mV). This 0.1V is the signal the IC will measure.
- **Power Dissipation:** Using the power equation ($P = I^2 \times R$), passing 10A through a 0.01Ω resistor generates 1 Watt of heat. To safely implement R1 in a real circuit without overheating, you would typically select a component rated for 2W to 3W.

**The Filter Network (R2, R3, C1, C2, C3)**

The IC does not measure R1 directly; the signal passes through a precisely arranged RC filter to remove high-frequency noise from inverters or chargers before it reaches the **SRP** (Sense Resistor Positive) and **SRN** (Sense Resistor Negative) pins.

This specific arrangement of two resistors and three capacitors provides two types of noise filtering:

- **Common-Mode Filtering (R2+C1 and R3+C2):**
  R2 (100Ω) and C1 (100nF) form a low-pass filter on the positive line, while R3 and C2 form an identical filter on the negative line. These capacitors tie directly to ground. Their job is to suppress **common-mode noise**—electrical interference that spikes on both the BATT- and PACK- lines simultaneously relative to the PCB ground.

- **Differential-Mode Filtering (C3):**
  C3 (100nF) is placed directly across the two measurement lines. This is the most critical capacitor for current sensing. It suppresses **differential-mode noise**—rapid voltage fluctuations that occur _between_ the two ends of the sense resistor. By stabilizing the voltage difference between SRP and SRN, C3 ensures the internal Coulomb counter in the BMS IC reads a steady DC value representing the true current, preventing erratic jumps in State of Charge (SOC) calculations in your software.

#### Another Calculation example

As an EV Engineer you are given an assignment to select an optimum value of sense resistor for current sensing application in a Battery management system

Maximum discharge current is 30A. According to IC, Vsrp_srn = 0.15V

Questions for this assignment

1. What is the value of Resistance of Sense Resistor?
2. What is the power rating of Sense Resistor?

**1. What is the value of Resistance of the Sense Resistor?**

The resistance is calculated using Ohm’s Law ($V = I \times R$). You want the resistor to drop exactly the maximum measurable voltage of the IC (0.15V) when the maximum current (30A) is flowing.

- $R_{sense} = \frac{V_{srp\_srn}}{I_{max}}$
- $R_{sense} = \frac{0.15\text{ V}}{30\text{ A}}$
- $R_{sense} = 0.005\text{ }\Omega$

**Answer:** The optimum resistance value is **5 mΩ (milliohms)**.

**2. What is the power rating of the Sense Resistor?**

First, you must calculate the actual power the resistor will dissipate as heat during the maximum 30A continuous discharge. This uses the power equation ($P = I^2 \times R$ or $P = V \times I$).

- $P_{dissipated} = 30\text{ A} \times 0.15\text{ V}$
- $P_{dissipated} = 4.5\text{ Watts}$

However, the _power rating_ of the component must be higher than the actual dissipated power. In EV and hardware design, it is standard practice to apply a derating factor (typically 1.5x to 2x) so the resistor does not operate at its thermal limit, which prevents overheating and limits resistance drift due to the Temperature Coefficient of Resistance (TCR).

- $P_{rating} = 4.5\text{ W} \times 2\text{ (safety margin)}$
- $P_{rating} = 9\text{ Watts}$

**Answer:** The sense resistor must dissipate 4.5W of heat at peak current. Therefore, you should select a sense resistor with a **minimum power rating of 7W to 10W**. (In practice, EV engineers often achieve this by placing multiple standard 3W or 5W shunt resistors in parallel to distribute the heat on the PCB).

#### Current sense Resistor with External amplfier

![with external amplifier](./image/Current_sense_Resistor_with_External_amplfier.png)

To calculate the values for all components in this differential amplifier circuit, you must work backward from the target ADC voltage down to the physical battery current. Here is the step-by-step engineering process used to derive the values in the schematic.

**Step 1: Size the Shunt Resistor (R5)**

First, determine how much resistance is needed to generate a measurable voltage without generating excessive heat at the maximum current ($62.5A$).

- If we select a standard, ultra-low $500 \mu\Omega$ ($0.0005 \Omega$) shunt resistor:

$$V_{shunt} = I_{max} \times R5$$

$$V_{shunt} = 62.5 A \times 0.0005 \Omega = 0.03125 V \text{ (or } 31.25 mV\text{)}$$

- Check the power dissipation to ensure the resistor won't melt:

$$P = I^2 \times R = 62.5^2 \times 0.0005 = 1.95 W$$

A standard 3W or 5W rated surface-mount shunt resistor will safely handle this.

**Step 2: Calculate the Required Amplifier Gain**

The microcontroller's ADC has a maximum input range of $5V$. You must scale the tiny $31.25mV$ signal up to exactly $5V$ to utilize the full resolution of the ADC.

- $$Gain (A_v) = \frac{V_{out\_max}}{V_{in\_max}}$$

- $$Gain = \frac{5 V}{0.03125 V} = 160$$

The operational amplifier needs a hardware gain of exactly 160.

**Step 3: Calculate the Gain Resistors (R1, R2, R3, R4)**

In a standard differential amplifier topology, the gain is set by the ratio of the feedback resistor to the input resistor. To maintain symmetry and reject common-mode noise, the resistors must form matched pairs: $R1 = R2$ and $R3 = R4$.

- $$Gain = \frac{R4}{R1}$$

- $$160 = \frac{R4}{R1}$$

- You must select a baseline value for the input resistors (R1 and R2). A value of $100 \Omega$ is chosen here to limit input bias current errors without introducing excessive thermal noise.
- $$R4 = 160 \times 100 \Omega = 16,000 \Omega \text{ (16k}\Omega\text{)}$$

Therefore, $R1$ and $R2$ are $100 \Omega$, and $R3$ and $R4$ are $16k\Omega$.

**Step 4: Calculate the Active Filter Capacitors (C1, C2, C3)**

The capacitors combined with the resistors form an active low-pass filter to strip away high-frequency inverter or charger noise. In this topology, the primary cutoff frequency ($f_c$) is determined by the feedback loop components (R4 and C3).

- $$f_c = \frac{1}{2 \pi \times R4 \times C3}$$

- Using the $16k\Omega$ resistor and selecting a standard $220 pF$ capacitor:

$$f_c = \frac{1}{2 \pi \times 16000 \times (220 \times 10^{-12})}$$

$$f_c \approx 45,200 \text{ Hz (45.2 kHz)}$$

This is an ideal cutoff frequency for a BMS. It is fast enough to instantly track DC current changes during hard acceleration, but slow enough to heavily attenuate $100 kHz$ switching noise from motor controllers. To keep the differential amplifier balanced, $C1$ is also matched to $220 pF$.

**Step 5: Size the Output Capacitor (C4)**

The $100nF$ ($0.1\mu F$) capacitor at the output node (VF1) does not dictate the amplifier's gain or primary filtering. It acts purely as a charge reservoir for the microcontroller's ADC. When the internal ADC sample-and-hold switch closes, it draws a sudden micro-surge of current. C4 provides this instantaneous charge, ensuring the 5V signal remains rock-solid and doesn't droop during the microsecond the ADC is taking its reading.

#### Another Calculation example

As an EV engineer, you are given an assignment to design the current sensing circuit using Opamp to measure a maximum current of 40 Amp. ADC range is 0-3.3V
Calculate the following:

- Sense Resistor: Value and Wattage
- Opamp Rf and Ri resistors

**1. Sense Resistor Selection**

To measure 40A without generating excessive heat, you should select an ultra-low standard shunt value, such as 1 mΩ.

- **Resistance Value:** **1 mΩ (0.001 Ω)**
- **Maximum Voltage Drop:** $V = I \times R$
  40A × 0.001Ω = 0.04V (40mV maximum signal).
- **Actual Power Dissipated:** $P = I^2 \times R$
  (40A)² × 0.001Ω = 1.6 Watts of physical heat generated at peak continuous load.
- **Component Wattage Rating:** Applying a standard EV thermal safety derating factor of 2x (1.6W × 2 = 3.2W), you must select a component with a **minimum rating of 3W to 5W** to prevent resistance drift from overheating.

**2. Op-amp Resistor Selection (Ri and Rf)**

You must configure the operational amplifier to scale the peak 40mV signal up to the microcontroller's 3.3V maximum.

- **Target Hardware Gain:** $Gain = \frac{V_{out\_max}}{V_{in\_max}}$
  3.3V / 0.04V = **82.5**
- **Input Resistor (Ri):** Select a baseline input resistor value low enough to minimize thermal noise but high enough to prevent excessive current draw from the sensing lines.
  **Ri = 100 Ω**
- **Feedback Resistor (Rf):** In a standard differential amplifier topology, the gain is set by the ratio of Rf to Ri ($Gain = \frac{Rf}{Ri}$).
  $Rf = Gain \times Ri$
  82.5 × 100Ω = **8,250 Ω (8.25 kΩ)**

Using **100 Ω for Ri** and **8.25 kΩ for Rf** (which is a standard 1% tolerance E96 series value) will provide exactly the 82.5x gain required to perfectly map your 40A range to the 0-3.3V ADC.

### Current sensing with Hall effect sensor

- This technique of current sensing is isolated.
- Power dissipation across the sense resistor is eliminated
- Useful for high current measurements
- It can sense both AC and DC currents

**Hall effect sensor Principle**

- When a current-carrying conductor is placed into a magnetic field, a voltage will be generated perpendicular to both the current and the field. This principle is known as the Hall effect.

- The Hall element fits inside the gap of the core.
- This hall elements generates the magnetic field based on the target current and converts into proportional voltage.

## Temperature Monitoring

## Columb Counting

## Cell balancing

- It is the process of equalizing the state of charge (SoC) and voltage across individual cells in a multi-cell battery pack.

### Why Cell Balancing Matters

- **Prevents Damage:** Stops weaker cells from over-discharging and stronger cells from overcharging, which can cause permanent damage or thermal runaway.
- **Maximizes Capacity:** Ensures the entire pack delivers its maximum usable capacity and extended run time.
- **Combats Mismatch:** Corrects natural cell variations caused by aging, manufacturing differences, and different [self-discharge rates](0.6.4, 0.6.12).

### Passive Cell Balancing

- Passive cell balancing bleeds off excess energy from higher-voltage cells as heat using a bypass resistor and a switch.
- **Pros:** Low cost, simple hardware design, and highly reliable.
- **Cons:** Wastes energy as heat (dissipative) and does not improve overall run time.

### Active Cell Balancing

- Active cell balancing redistributes energy by moving excess charge from stronger (higher-voltage) cells to weaker (lower-voltage) cells using capacitors, inductors, or transformers.
- **Pros:** Highly efficient, does not waste energy, and works during both charging and discharging cycles.
- **Cons:** Complex control algorithms, higher component count, and expensive production costs.

## BMS IC Selection

1. Battery Cell Chemistry

- 3.2V or 3.7V cell of lithium-ion(Li-ion) or lithium polymer(LiPo)

2. Number of Cells in Series

- 4 or 5 series cell for 12V battery pack

3. Protection

- Over voltage
- Under voltage
- Over current
- Short circuit
- open wire
- Over temperature
- Under temperature

4. Cell Balancing

- Passive
- Active

5. Monitoring

- Voltage
- Current
- Temperature

6. SoC estimation technique

7. FET Control

8. Fault Detection

9. Interfacing protocol

- I2C
- UART
- SPI

10. External MCU required?

- Yes

11. BMS IC grade

- Industial
- Automotive

## Power management

1. 12V to 5V convertion

- TLV1117-50IDCYR

2. 5V to 3.3V convertion

- TLV1117-33IDDCYR

## BMS design for 12V Application
