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
