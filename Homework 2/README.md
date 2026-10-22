# 1.Series Circuit Analysis (5 V DC)

This document contains the calculations for the series circuit, fulfilling the requirements for selecting resistor values, calculating current, voltage drops, power dissipation, and verifying Kirchhoff's Voltage Law (KVL).

## 2. Component Selection

*   **Source Voltage ($V_s$):** 5 V
*   **LED Forward Voltage ($V_{LED}$):** 2 V (theoretical target)
*   **Chosen Resistors:** Two $100\ \Omega$ resistors connected in series.
    *   $R_1 = 100\ \Omega$
    *   $R_2 = 100\ \Omega$
*   **Total Resistance ($R_{total}$):** $100\ \Omega + 100\ \Omega = 200\ \Omega$

## 3. Calculations and KVL Verification

### A. Calculate the Current
Using Ohm's Law to find the theoretical current passing through the circuit:
$$I = \frac{V_s - V_{LED}}{R_{total}} = \frac{3\ V}{200\ \Omega} = 0.015\ A$$

**Current ($I$):** $15\ mA$ 
*(Note: This falls perfectly within the required 5-20 mA range).*

### B. Voltage Drops
Calculating the voltage drop across each individual resistor ($V = I \times R$):
*   **$V_{R1}$:** $0.015\ A \times 100\ \Omega = 1.5\ V$
*   **$V_{R2}$:** $0.015\ A \times 100\ \Omega = 1.5\ V$

### C. Power Dissipated
Calculating the power dissipated as heat by each resistor ($P = V \times I$):
*   **$P_{R1}$:** $1.5\ V \times 0.015\ A = 0.0225\ W$ ($22.5\ mW$)
*   **$P_{R2}$:** $1.5\ V \times 0.015\ A = 0.0225\ W$ ($22.5\ mW$)

### D. Verify KVL (Kirchhoff's Voltage Law)
KVL states that the sum of the voltage drops in a closed loop must equal the source voltage. 

$$V_{R1} + V_{R2} + V_{LED} = V_s$$
$$1.5\ V + 1.5\ V + 2.0\ V = 5.0\ V$$
$$5.0\ V = 5.0\ V$$

## 4. Simulation Results

![Circuit Simulation](5c4ca6fc-e37b-44f1-9bad-e2136a3dd386.png)

The simulation confirms that the circuit behaves as expected and operates safely. As shown in the simulation output, the current flowing through the circuit is 15.855 mA, which successfully meets the 5-20 mA requirement. 

The slight difference between our theoretical calculation (15 mA) and the simulated current (15.855 mA) occurs because the simulator uses a realistic diode model. Instead of a fixed 2V drop, the specific LED model in the simulation has a forward voltage of 1.829 V at this current level. The overall circuit logic and KVL principles remain completely valid.

# Parallel Circuit Analysis (9 V DC)

This document contains the calculations for the parallel circuit, fulfilling the requirements for selecting resistor values, calculating branch currents, total current, power dissipation, and verifying Kirchhoff's Current Law (KCL) and Voltage Law (KVL).

## 2. Component Selection

*   **Source Voltage ($V_s$):** 9 V DC
*   **LED Forward Voltage ($V_{LED}$):** 2 V (assumed target for both LEDs)
*   **Voltage required across resistors ($V_R$):** $9\ V - 2\ V = 7\ V$ (same for both parallel branches)
*   **Chosen Resistors:** 
    *   Branch 1: $R_1 = 600\ \Omega$
    *   Branch 2: $R_2 = 900\ \Omega$

## 3. Calculations and Law Verifications

### A. Calculate Each Branch Current
In a parallel circuit, each branch receives the full source voltage. Therefore, the voltage drop across the resistors in each branch is 7 V. Using Ohm's Law ($I = V / R$):

*   **Branch 1 Current ($I_1$):** 
    $$I_1 = \frac{7\ V}{600\ \Omega} \approx 0.01167\ A\ (11.67\ mA)$$
*   **Branch 2 Current ($I_2$):** 
    $$I_2 = \frac{7\ V}{900\ \Omega} \approx 0.00778\ A\ (7.78\ mA)$$

*(Note: Both currents are different and successfully fall within the required 5-20 mA range).*

### B. Calculate Total Current & Verify KCL
Kirchhoff's Current Law (KCL) states that the total current entering a junction equals the sum of the currents leaving the junction (the individual branch currents).

$$I_{total} = I_1 + I_2$$
$$I_{total} = 11.67\ mA + 7.78\ mA = 19.45\ mA$$

**Total Current:** $19.45\ mA$ (This verifies KCL).

### C. Power Dissipated by Resistors
Calculating the power dissipated as heat by each resistor ($P = V \times I$):

*   **$P_{R1}$:** $7\ V \times 0.01167\ A \approx 0.0817\ W\ (81.7\ mW)$
*   **$P_{R2}$:** $7\ V \times 0.00778\ A \approx 0.0545\ W\ (54.5\ mW)$

### D. Verify KVL (Kirchhoff's Voltage Law)
KVL states that the sum of the voltage drops in any closed loop must equal the source voltage. We verify this for each parallel loop independently:

**Loop 1 (Branch 1):**
$$V_{R1} + V_{LED1} = V_s$$
$$7\ V + 2\ V = 9\ V$$
$$9\ V = 9\ V$$

**Loop 2 (Branch 2):**
$$V_{R2} + V_{LED2} = V_s$$
$$7\ V + 2\ V = 9\ V$$
$$9\ V = 9\ V$$

**Conclusion:** Both KCL and KVL are verified successfully.

## 4. Simulation Results

![Parallel Circuit Simulation](79d242bd-6118-4995-b651-62a26b34e27e.png)

The simulation visualizes the parallel circuit powered by the 9V DC source. It confirms the circuit structure, showing the total current splitting into the two separate branches containing the $900\ \Omega$ and $600\ \Omega$ resistors, which successfully illuminate both LEDs independently.

# 3. RC Circuit (12 V DC)

## Requirement 1: Build the Circuit
*   **Components Used:** A 12 V DC voltage source, a push button, a $1\ k\Omega$ resistor, a standard LED, and two $100\ \mu F$ capacitors.
*   **Structure:** The circuit connects the 12V source through a push button to the capacitors. A resistor ($1\ k\Omega$) and an LED are connected in series with each other, and this combination is placed in parallel with the capacitors to provide a discharge path.

## Requirement 2: Button Press Behavior
*   **Pressing the button (Charging):** The 12V source is directly connected to the circuit. The capacitors charge up quickly, and the LED turns on.
*   **Releasing the button (Discharging):** The 12V source is disconnected. The capacitors now act as the power source, discharging their stored energy through the $1\ k\Omega$ resistor and the LED. This causes the LED to fade out gradually as the voltage drops.

## Requirement 3: Compare Series vs. Parallel Configurations
To compare the behaviors, the circuit was simulated in Falstad using two different capacitor arrangements:

*   **Parallel Configuration:** The two capacitors are placed side-by-side. The LED fades out much slower.
    ![Parallel RC Circuit](INSERT_PARALLEL_IMAGE_LINK_HERE.png)
*   **Series Configuration:** The two capacitors are connected end-to-end. The LED fades out much faster.
    ![Series RC Circuit](INSERT_SERIES_IMAGE_LINK_HERE.png)

## Requirement 4: Equivalent Capacitance and RC Time Constant
The resistor used for discharging is $R = 1000\ \Omega$.

**A. Parallel Configuration**
*   **Equivalent Capacitance ($C_{eq}$):** $C_1 + C_2 = 100\ \mu F + 100\ \mu F = 200\ \mu F\ (0.0002\ F)$
*   **RC Time Constant ($\tau$):** $\tau = R \times C_{eq} = 1000\ \Omega \times 0.0002\ F = 0.2\ seconds$

**B. Series Configuration**
*   **Equivalent Capacitance ($C_{eq}$):** $\frac{C_1 \times C_2}{C_1 + C_2} = \frac{100 \times 100}{100 + 100} = 50\ \mu F\ (0.00005\ F)$
*   **RC Time Constant ($\tau$):** $\tau = R \times C_{eq} = 1000\ \Omega \times 0.00005\ F = 0.05\ seconds$

