# Homework 3 - Fan Speed Control System

## Implementation Details
This project simulates a fan speed control system using an ESP32 microcontroller. The system reads the desired speed from a potentiometer and adjusts the brightness of an external LED using PWM to represent the fan speed. An RGB LED indicates the current operating level (Low, Medium, High), and a buzzer provides an audio notification when the system enters the highest speed range. The built-in LED acts as a system heartbeat, blinking continuously and independently of the other components.

## Hardware Connections
* **Potentiometer:** 
  * VCC to 3.3V
  * GND to GND
  * Wiper (middle pin) to GPIO [Inserează Pin]
* **External LED (Fan Speed):** 
  * Anode to GPIO [Inserează Pin] via a 220Ω resistor
  * Cathode to GND
* **RGB LED (Status Indicator):**
  * Common Cathode to GND
  * Red Pin to GPIO [Inserează Pin] via a 220Ω resistor
  * Green Pin to GPIO [Inserează Pin] via a 220Ω resistor
  * Blue Pin to GPIO [Inserează Pin] via a 220Ω resistor
* **Buzzer:**
  * Positive (+) to GPIO [Inserează Pin] via a 220Ω resistor
  * Negative (-) to GND
* **System Heartbeat:** Uses the ESP32 built-in LED (GPIO 2).

## Main Functionalities
1. **System Heartbeat:** The built-in LED blinks independently using `millis()` to indicate the controller is running.
2. **Fan Speed Control:** The external yellow LED's brightness is controlled via PWM, mapped to the ADC readings from the potentiometer.
3. **RGB Status Indicator:** 
   * Low speed (Lower third of ADC): Blue
   * Medium speed (Middle third of ADC): Yellow (Red + Green)
   * High speed (Upper third of ADC): Red
4. **Sound Notifications:** The buzzer plays a short tone only once upon entering the "High speed" threshold.
5. **Serial Debugging:** Continuously prints the raw ADC value, the calculated PWM value, and the current operating level (Low/Medium/High) to the Serial Monitor.

## Circuit Schematic and Assembly
![Assembled Circuit](nume_poza_circuit.jpg)
*(Note: Replace 'nume_poza_circuit.jpg' with the actual filename of your uploaded photo)*

[Optional: Insert Schematic Image Here]

## Video Demonstration
[Link to the video demonstration](nume_fisier_video.mp4)
*(Note: Replace 'nume_fisier_video.mp4' with the actual filename or a YouTube/Drive link if the file is too large for GitHub)*
