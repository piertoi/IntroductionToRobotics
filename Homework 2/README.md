# Series Circuit Analysis (5 V DC)

This document contains the calculations for the series circuit, fulfilling the requirements for selecting resistor values, calculating current, voltage drops, power dissipation, and verifying Kirchhoff's Voltage Law (KVL).

## 2. Component Selection

*   **Source Voltage ($V_s$):** 5 V
*   **LED Forward Voltage ($V_{LED}$):** 2 V
*   **Voltage required across resistors ($V_R$):** $5\ V - 2\ V = 3\ V$
*   **Chosen Resistors:** Two $100\ \Omega$ resistors connected in series.
    *   $R_1 = 100\ \Omega$
    *   $R_2 = 100\ \Omega$
*   **Total Resistance ($R_{total}$):** $100\ \Omega + 100\ \Omega = 200\ \Omega$

## 3. Calculations and KVL Verification

### A. Calculate the Current
Using Ohm's Law ($I = V / R$) to find the real current passing through the circuit:
$$I = \frac{V_R}{R_{total}} = \frac{3\ V}{200\ \Omega} = 0.015\ A$$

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

**Conclusion:** KVL is verified successfully. The sum of the voltage drops equals the source voltage.
