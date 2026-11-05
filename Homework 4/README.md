# Homework 4 - Smart Lamp Controller

## Overview
This project implements a Smart Lamp Controller using an ESP32 microcontroller, developed within the PlatformIO environment using the Arduino framework. It fulfills all four mandatory checkpoints from Laboratory 3, Section 5, demonstrating advanced concepts such as hardware interrupts, software debouncing, non-blocking timing, and state machines.

## Features & Operating Modes
The smart lamp operates in four distinct modes, cycled through via short button presses:
1.  **OFF**: Lamp is completely turned off (0% PWM).
2.  **DIM**: Lamp is at approximately 25% brightness.
3.  **FULL**: Lamp is at 100% brightness.
4.  **BLINK**: Lamp continuously switches between ON (100%) and OFF every second.

**Interactions:**
*   **Short Press**: Advances to the next operating mode.
*   **Long Press (>= 1000 ms)**: Immediately turns the lamp OFF, regardless of the current mode. Releasing the button after a long press does not trigger a short press action.

## Hardware Setup
*   **Microcontroller**: ESP32
*   **Button**: Connected to **GPIO21** (Configured as `INPUT_PULLUP`).
*   **Lamp LED**: Connected to **GPIO18** (Controlled via PWM).
*   **Heartbeat LED**: Built-in LED on **GPIO2**.

## Key Design Decisions & Implementation Details

As per the assignment requirements, the system architecture relies on three core concepts:

### 1. Interrupt-Assisted Debouncing (Hybrid Approach)
To ensure immediate response without blocking the CPU or falling victim to mechanical switch bounce, a hybrid approach was chosen:
*   **Hardware Interrupt**: An interrupt is attached to `GPIO21` triggering on a `FALLING` edge. The Interrupt Service Routine (ISR) is kept deliberately extremely short (utilizing `IRAM_ATTR`). It only sets a `volatile bool interruptFlag = true`, offloading all processing to the main loop. 
*   **Software Validation (Debounce)**: Once the main `loop()` catches the flag, a non-blocking debounce timer (30ms) begins. It uses a State Machine to poll the pin after the delay, verifying if the `LOW` state is stable, thus filtering out electrical noise and mechanical bouncing without using `delay()`.

### 2. State Machine for Press Duration (Short vs. Long)
To differentiate between short and long presses smoothly:
*   The button state is tracked through a custom `enum class StareButon` (`IDLE`, `VALIDARE_APASARE`, `APASAT`, `VALIDARE_ELIBERARE`).
*   While in the `APASAT` (Pressed) state, the system continuously compares the current time against the press start time. 
*   If the duration exceeds 1000ms, a `longPressHandled` flag is set to `true`, and the lamp shuts off. When the button is eventually released, the system checks this flag to prevent accidental advancement to the next mode.

### 3. Non-Blocking Timing (`millis()`)
The `delay()` function is strictly avoided to allow continuous checking of the button states and simultaneous LED operations.
*   **Independent Heartbeat**: The ESP32's built-in LED blinks completely independently of the main lamp, acting as a system heartbeat.
*   **Independent Blinking**: The `BLINK` mode for the external lamp runs on its own timing variable (`lastLampBlinkTime`). 
*   This separation ensures that a long button press or a state transition does not interrupt the heartbeat rhythm.

## Repository Contents
*   `src/main.cpp`: The main application code.
*   `platformio.ini`: PlatformIO configuration file.
*   `README.md`: Project documentation.
*   *(Include your schematic file here, e.g., `schematic.png/pdf`)*
*   *([Include a link or the file for the demonstration video here](https://youtu.be/CeoLYR5alMs))*

## How to Run
1.  Open the folder in VS Code with the PlatformIO extension installed.
2.  Ensure your ESP32 is connected via USB.
3.  Click the "Upload" arrow in the PlatformIO toolbar.
4.  Open the Serial Monitor at `115200` baud rate to view state transition logs.
```eof

### Ce mai trebuie să faci înainte de predare:
1.  Nu uita să adaugi în folderul de pe GitHub (lângă acest README și cod) o **schemă a circuitului** (o poți face rapid în Fritzing, Tinkercad sau chiar desenată curat pe foaie și pozată).
2.  Nu uita să adaugi **videoclipul demonstrativ** în care arăți că merg cele 4 moduri, că merge "long press-ul" care o stinge, și că poți lăsa pe modul BLINK în timp ce led-ul mic de pe placă clipește și el independent. Pui video-ul în folder sau pui un link către el de pe YouTube/Google Drive direct în README la secțiunea *Repository Contents*. Succes la predare!
