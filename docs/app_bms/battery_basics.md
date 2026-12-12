# Battery Fundamentals

## Table of Contents

* [Introduction & Basic Units](#1-introduction--basic-units)
* [Battery Capacity & Runtime](#2-battery-capacity--runtime)
* [Real-World Limitations & Impedance](#3-real-world-limitations--impedance)
* [Watt-Hours ($Wh$) & Energy Comparison](#4-watt-hours-wh--energy-comparison)
* [Series & Parallel Connections](#5-series--parallel-connections)
  * [Series Connections](#a-series-connections)
  * [Parallel Connections](#b-parallel-connections)
  * [Combination Configurations (Series-Parallel)](#c-combination-configurations-series-parallel)
  * [Critical Rules for Pack Building](#d-critical-rules-for-pack-building)
* [C-Ratings](#6-c-ratings)

## 1. Introduction & Basic Units

### **Voltage ($V$):**

* This is a measure of electrical potential difference (or "electrical pressure").
* **Nominal Voltage:** The label voltage of a battery is not its exact voltage at all times, but rather a "nominal voltage." This represents the average voltage of a fully charged battery delivering its rated capacity under specific conditions, measured at the midpoint of discharge (between a full charge and a full discharge) .
* **Example:** A Nickel-Metal Hydride (NiMH) cell starts at close to 1.5V when fully charged. At the end of its discharge cycle, its voltage drops to about 1.0V. The midpoint of this discharge curve is 1.2V, which is why its nominal voltage is rated at 1.2V .
* **Nominal Chemistry Values:**
  * Nickel-Metal Hydride (NiMH) / Nickel-Cadmium (NiCd): **1.2V**
  * Alkaline: **1.5V**
  * Lithium-ion (Li-ion): **3.7V** (or packs with multiples of this, e.g., 7.4V, 11.1V, 14.8V)
* **Device Compatibility:** Operating a device at a voltage higher or lower than its design specifications can degrade performance or cause permanent damage. Fortunately, many standard household devices designed for AA/AAA cells are built to operate across a flexible window from 1.0V to 1.5V.

### **Amperes / Amps ($I$):**

* The measure of instantaneous electrical flow (the rate at which electrons pass through a circuit).
* **The "Current Demand" Rule:** A critical physical concept is that voltage sources (like batteries) only deliver as much electrical current as the connected load actually requires. The battery does not "push" its full capability into a device.
* ***Example:*** A 2Ah battery is physically capable of delivering over 4 Amps of current for 30min . However, when connected to a tiny motor that only draws 2 milliamperes (2mA), the battery only outputs 2mA, allowing it to run for hundreds of hours . The resistance and complexity of the load (like a microcontroller drawing dynamic current depending on its tasks) dictate the exact instantaneous draw .

## 2. Battery Capacity ($Ah$ / $mAh$) & Runtime

* **Amp-hours ($Ah$) and Milliamp-hours ($mAh$):** Capacity measures the total charge stored in a battery, indicating how long it can deliver current before depleting its energy .
  * *Conversion:* $1\text{ Ah} = 1000\text{ mAh}$ (milliamp-hours) .
* **Ideal Runtime Equation:**
  $$\text{Runtime (Hours)} = \frac{\text{Capacity (Ah)}}{\text{Load Current (Amps)}}$$
  * *Example:* An Xbox controller draws 450mA of current. Using a rechargeable AA battery pack with a rated capacity of 2800mAh (2.8Ah), the estimated runtime is:
    $$\text{Runtime} = \frac{2800\text{ mAh}}{450\text{ mA}} \approx 6.22\text{ hours} \quad $$
* **Disposable/Alkaline Capacity Mystery:** Non-rechargeable (disposable) alkaline batteries typically do not print their capacity in mAh or Ah on the label . This is because their effective capacity is extremely sensitive to the current draw of the device they power—heavy loads reduce their chemical efficiency drastically, while ultra-low loads let them deliver near-maximum capacity .

## 3. Real-World Limitations & Impedance

In an ideal world, a 2Ah battery could deliver 2 Amps for 1 hour, or 120 Amps for 1 minute . In reality, trying to draw 120 Amps from a standard AA battery results in a peak output of only about 9 Amps, accompanied by massive internal heating . This is due to two key limiting factors:

* **Internal Impedance ($R_{\text{internal}}$):** Also referred to as internal resistance, this is a physical bottleneck caused by the chemical reactions, electrolyte, and electrodes inside the battery . From an electrical schematic perspective, it behaves like a tiny resistor wired in series inside the battery . This resistance limits the maximum current draw and converts a portion of the battery's energy directly into waste heat.

* **Capacity Loss Under High Loads:** Drawing high currents causes the battery to lose more energy to internal heating ($I^2R$ losses) . For example, a nominal 2Ah battery might yield its full 2Ah capacity when discharged under a slow, gentle 400mA draw. But when discharged at a heavy 4A draw, its effective capacity drops to only 1.7Ah because of energy lost to internal heat.

* **Voltage Sag:** The current flowing through the battery's internal resistance causes an internal voltage drop. As the load current increases, the usable voltage at the battery's external terminals drops . This terminal voltage behavior is represented by the following equation:

  $$V_{\text{terminal}} = V_{\text{oc}} - (I \times R_{\text{internal}})$$

  **Where:**
  * $V_{\text{terminal}}$ = Voltage under load (Volts)
  * $V_{\text{oc}}$ = Open-circuit resting voltage (Volts)
  * $I$ = Current drawn by the load (Amps)
  * $R_{\text{internal}}$ = Internal resistance of the battery (Ohms)
  * $(I \times R_{\text{internal}})$ = The voltage sag amount (Volts)

  **Open-Circuit Voltage:** Open-circuit voltage (abbreviated as OCV or $V_{\text{oc}}$) is the maximum possible electrical potential difference between the positive and negative terminals of a battery or power source when no current is flowing and no external load is connected.

  **Real-World Example:**
  If you measure a disconnected lithium-ion cell with a standard digital multimeter (which draws almost zero current), it might read 4.20V ($V_{\text{oc}}$). The exact millisecond you connect that cell to a bright flashlight, the meter might drop to 3.95V ($V_{\text{terminal}}$). The missing 0.25V is the voltage sag, but the battery's underlying open-circuit potential remains 4.20V.

## 4. Watt-Hours ($Wh$) & Energy Comparison

* **The Watt-Hour ($Wh$):** To compare the true energy storage of batteries of different voltages, we must look at Watt-hours. While Amp-hours only measure total charge capacity, Watt-hours account for voltage .
* **The Watt-Hour Equation:**
  $$\text{Watt-hours (Wh)} = \text{Volts (V)} \times \text{Amp-hours (Ah)} \quad $$
* **Comparing Stored Energy (Apples-to-Apples):**
  * *1.2V AA Battery (2.0Ah capacity):*
    $$1.2\text{ V} \times 2.0\text{ Ah} = 2.4\text{ Wh} \quad $$
  * *9.6V Battery Pack (2.0Ah capacity):*
    $$9.6\text{ V} \times 2.0\text{ Ah} = 19.2\text{ Wh} \quad $$
  * Even though both batteries have identical 2Ah capacities, the 9.6V pack stores **exactly 8 times more energy** ($19.2\text{ Wh} / 2.4\text{ Wh} = 8$) because it operates at a higher voltage .
* **Watts (Power) & Charge Calculations:**
  * **Watts ($W$):** A measure of power, which represents the instantaneous rate of energy transfer or consumption .
    $$\text{Watts (W)} = \text{Volts (V)} \times \text{Amps (I)} \quad $$
  * *Charging Example:* A portable power station (like the Tenergy T320) has an input rating of 15V at 3A . The recharging rate is:
    $$\text{Power} = 15\text{ V} \times 3\text{ A} = 45\text{ Watts} \quad $$
  * If the station has a capacity of 300Wh, we can calculate the estimated recharging time:
    $$\text{Recharging Time} = \frac{\text{Capacity (Wh)}}{\text{Charging Power (W)}} = \frac{300\text{ Wh}}{45\text{ W}} \approx 6.67\text{ hours (approx. 6 hrs and 40 mins)} \quad $$

## 5. Series & Parallel Connections
When building custom battery packs, individual battery cells are wired together in different combinations to achieve the desired voltage and capacity .

### A. Series Connections
* **Wiring Method:** The negative terminal of one cell is connected to the positive terminal of the next cell .
* **Effect:** **Increases total voltage**, while capacity ($Ah$) remains the same .
* **Example:** Connecting four 3.7V, 2600mAh Li-ion cells in series yields:
  * $\text{Total Voltage} = 3.7\text{ V} \times 4 = 14.8\text{ V}$ 
  * $\text{Total Capacity} = 2600\text{ mAh}$ 
* **Cell Failure Effect:** If a cell in a series configuration fails or is disconnected, the circuit is broken or the total voltage is severely reduced . The pack will not be able to deliver its full power or run the application .

### B. Parallel Connections
* **Wiring Method:** The positive terminal of one battery is connected to the positive terminal of the next, and all negative terminals are connected together .
* **Effect:** **Increases total capacity ($Ah$)**, while voltage remains the same .
* **Example:** Connecting four 3.7V, 2600mAh Li-ion cells in parallel yields:
  * $\text{Total Voltage} = 3.7\text{ V}$ 
  * $\text{Total Capacity} = 2600\text{ mAh} \times 4 = 10,400\text{ mAh (10.4Ah)}$ 
* **Cell Failure Effect:** If a cell fails or is removed from a parallel group, the voltage remains unchanged . The total capacity (and thus the runtime) of the pack will be reduced, but the remaining functional cells can still keep the application running.

### C. Combination Configurations (Series-Parallel)
* **Wiring Method:** Cells are connected in groups of parallel cells first, and then those parallel groups are connected in series .
* **Why Parallel First?** Connecting parallel groups first is highly efficient, particularly for Lithium-ion cells . It allows you to monitor and protect multiple parallel cells together, requiring only **one protection circuit board (PCB)** for the entire pack instead of a separate board for each cell.
* **Example:** Taking four 3.7V, 2600mAh cells, connecting them in two groups of two-cells-in-parallel, and then connecting those two groups in series yields:
  * $\text{Parallel Groups Capacity} = 2600\text{ mAh} \times 2 = 5200\text{ mAh}$ (Voltage remains 3.7V) 
  * $\text{Series Connection of Groups Voltage} = 3.7\text{ V} \times 2 = 7.4\text{ V}$ (Capacity remains 5200mAh)
  * *Result:* A 7.4V, 5200mAh pack utilizing only a single protection board .

### D. Critical Rules for Pack Building
1. **Match Cell Specifications:** Always choose cells of the same chemistry, nominal capacity, age, and internal resistance . Mismatched cells can cause severe cell strain, uneven discharging, overheating, and dangerous pack failure.
2. **Align Charging Rates:** Match your charger's output current to the battery pack's standard charging rate . A current that is too high strains cells and reduces lifespan; a current that is too low results in excessively slow charging times .
3. **Application Considerations:** Always analyze environmental factors such as operating temperature limits, physical size/weight limits, and structural durability needs.

## 6. C-Ratings
* **C-Rating Definition:** An informal, industry-standard multiplier used to describe the **maximum safe continuous discharge current** a battery can deliver without overheating .
* **The Math:** The symbol "**C**" stands for the battery's nominal capacity in Amp-hours ($Ah$) .
  $$\text{Max Safe Discharge Current (Amps)} = \text{C-Rating} \times \text{Capacity (Ah)} \quad $$
* **Example Comparison:** Two identical-looking Li-ion packs both have a voltage of 11.1V and a capacity of 2200mAh (2.2Ah) :
  * *20C Pack:* Safe current limit is:
    $$20 \times 2.2\text{ Ah} = \mathbf{44\text{ Amps}} \quad $$
  * *40C Pack:* Safe current limit is:
    $$40 \times 2.2\text{ Ah} = \mathbf{88\text{ Amps}} \quad $$
* **Mathematical Strangeness of C-Ratings:** Standard dimensional analysis dictates that if you multiply a unit of capacity ($Ah$) by a unitless multiplier ($C$), your output should be in $Ah$ . However, the battery industry uses $C$ as an active multiplier to compute raw current ($Amps$), which violates standard math unit rules but remains the accepted standard .
