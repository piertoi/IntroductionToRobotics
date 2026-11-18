# Homework #6 - Three-Floor Elevator Controller

## 1. Overview
This project implements a realistic, event-driven three-floor elevator control system on the **ESP32** using the **native ESP-IDF framework**. The system coordinates floor request pushbuttons, pending request indicator LEDs, a movement status LED, a passive buzzer driven via the LEDC PWM peripheral, and a single-digit seven-segment display controlled through a **74HC595 8-bit shift register** (implemented as a bonus feature to reduce GPIO pin usage).

All operations—including button debouncing, state transitions, floor traversal, LED blinking, and multi-tone buzzer notifications—are executed in a strictly **non-blocking** architecture using `esp_timer_get_time()` elapsed-time checks and a responsive FreeRTOS loop.

---

## 2. Hardware Connections & GPIO Assignments

### ESP32 GPIO Mapping
| Component / Signal | ESP32 GPIO | Direction / Config | Description |
| :--- | :--- | :--- | :--- |
| **Floor 1 Button** | `GPIO 12` | Input (`GPIO_PULLUP_ENABLE`) | Request button for Floor 1 (Active LOW, connected to GND) |
| **Floor 2 Button** | `GPIO 14` | Input (`GPIO_PULLUP_ENABLE`) | Request button for Floor 2 (Active LOW, connected to GND) |
| **Floor 3 Button** | `GPIO 27` | Input (`GPIO_PULLUP_ENABLE`) | Request button for Floor 3 (Active LOW, connected to GND) |
| **Floor 1 Request LED** | `GPIO 19` | Output | Pending request indicator for Floor 1 |
| **Floor 2 Request LED** | `GPIO 5` | Output | Pending request indicator for Floor 2 |
| **Floor 3 Request LED** | `GPIO 17` | Output | Pending request indicator for Floor 3 |
| **Movement LED** | `GPIO 26` | Output | Blinks at 250 ms intervals while the elevator is in `MOVING` state |
| **Passive Buzzer** | `GPIO 4` | Output (LEDC PWM) | Audible notifications for door closing and floor arrival |
| **74HC595 `DS` (Pin 14)** | `GPIO 23` | Output | Serial Data Input (`SER`) |
| **74HC595 `ST_CP` (Pin 12)** | `GPIO 22` | Output | Storage Register Clock / Latch Pin (`RCLK`) |
| **74HC595 `SH_CP` (Pin 11)** | `GPIO 18` | Output | Shift Register Clock Pin (`SRCLK`) |

### Additional 74HC595 Wiring
* **Pin 16 (`VCC`)** & **Pin 10 (`MR` - Master Reset)**: Connected to ESP32 `3.3V` (with a `100nF` decoupling capacitor to `GND`).
* **Pin 8 (`GND`)** & **Pin 13 (`OE` - Output Enable)**: Connected to `GND`.

---

## 3. Bonus Feature: 74HC595 Shift Register & Bit-to-Segment Mapping

Instead of using 7–8 individual ESP32 GPIOs to drive the seven-segment display directly, a **74HC595 shift register** is used, requiring only **3 GPIO pins** (`GPIO 23`, `GPIO 22`, `GPIO 18`).

### Bit-to-Segment Wiring
The shift register parallel outputs (`Q0`–`Q7`) are wired sequentially to the display segments (`A`–`G` and `DP`) via current-limiting resistors:
* `Q0` (Bit 0 / LSB) $\rightarrow$ **Segment A**
* `Q1` (Bit 1) $\rightarrow$ **Segment B**
* `Q2` (Bit 2) $\rightarrow$ **Segment C**
* `Q3` (Bit 3) $\rightarrow$ **Segment D**
* `Q4` (Bit 4) $\rightarrow$ **Segment E**
* `Q5` (Bit 5) $\rightarrow$ **Segment F**
* `Q6` (Bit 6) $\rightarrow$ **Segment G**
* `Q7` (Bit 7 / MSB) $\rightarrow$ **Decimal Point (DP)**

### Shift Register Protocol & Bitmasks
Data is shifted out **MSB-first** (from Bit 7 down to Bit 0) using manually generated clock and latch signals (`shift_register_write()`):
1. `ST_CP` (Latch) is pulled `LOW`.
2. Each bit `i` (from `7` down to `0`) is placed on `DS` (`GPIO 23`), followed by a rising edge pulse on `SH_CP` (`GPIO 18`).
3. Once all 8 bits are shifted in, `ST_CP` (`GPIO 22`) is pulsed `HIGH` to latch the new digit onto the parallel outputs `Q0`–`Q7`.

| Digit | Active Segments | Binary Mask (`DP G F E D C B A`) | Hex Value |
| :---: | :--- | :---: | :---: |
| **0** | A, B, C, D, E, F | `0b00111111` | `0x3F` |
| **1** | B, C | `0b00000110` | `0x06` |
| **2** | A, B, D, E, G | `0b01011011` | `0x5B` |
| **3** | A, B, C, D, G | `0b01001111` | `0x4F` |

---

## 4. Elevator Finite State Machine (FSM) & Timings

The elevator starts at **Floor 1**, stationary, in the `DOORS_OPEN` state, displaying `1` on the seven-segment display.

1. **`STATE_DOORS_OPEN`**:
   * The elevator is stationary with its doors open.
   * After arriving at a floor, it remains in this state for at least `1500 ms` (`DOOR_OPENING_TIME_MS`) before servicing the next queued request.
   * At startup, the initial timestamp is offset so the first button press immediately initiates the door-closing sequence.
2. **`STATE_DOORS_CLOSING`**:
   * Triggered when a pending request exists in the queue.
   * Plays a short door-closing notification tone (`850 Hz` for `250 ms`) and waits `1500 ms` (`DOOR_CLOSING_TIME_MS`) to simulate the doors closing before movement begins.
3. **`STATE_MOVING`**:
   * The elevator moves toward `target_floor` one floor at a time (`2000 ms` per floor via `FLOOR_TRAVEL_TIME_MS`).
   * The seven-segment display updates sequentially as each intermediate floor is reached (e.g., `1 -> 2 -> 3`).
   * The Movement Indicator LED (`GPIO 26`) blinks continuously every `250 ms`.
4. **`STATE_ARRIVING`**:
   * Triggered upon reaching `target_floor`.
   * Turns off the Movement LED, plays a two-tone arrival chime (`1200 Hz` + `1600 Hz`), clears the serviced request from the queue, turns off the corresponding floor request LED, and transitions back to `STATE_DOORS_OPEN`.

---

## 5. Main Implementation Details

### Button Debouncing & Edge Detection
Each floor button uses software debouncing (`50 ms` stabilization window) paired with falling-edge detection (Active LOW with internal pull-up). Holding down a button will only register a single request.

### Request Queue (FIFO) & Duplicate Prevention
* Incoming requests are stored in a **First-In, First-Out (FIFO)** array (`request_queue`) alongside a boolean lookup table (`floor_requested`).
* **Duplicate filtering**: If a floor is already queued or currently being serviced, subsequent presses for that floor are ignored and logged via `ESP_LOGW`.
* **Current floor check**: If the elevator is stationary at Floor `X` in `STATE_DOORS_OPEN` (or `STATE_ARRIVING`) and button `X` is pressed, the request is considered already satisfied and ignored.
* **Pending Indicators**: The corresponding floor LED turns `ON` immediately when a request is accepted and remains illuminated until the elevator arrives at that floor and opens its doors.

### Non-Blocking Buzzer (LEDC PWM)
The passive buzzer on `GPIO 4` is driven by the ESP32 **LEDC hardware peripheral** (`LEDC_TIMER_0`, `LEDC_CHANNEL_0`, 10-bit resolution, 50% duty cycle when active). A dedicated non-blocking state machine (`update_buzzer()`) manages tone durations and pauses without halting button polling or elevator movement:
* **Door Closing Sound**: Single `850 Hz` tone (`250 ms`).
* **Arrival Sound**: Two-tone chime — `1200 Hz` (`180 ms`), `70 ms` pause, followed by `1600 Hz` (`250 ms`).

### ESP-IDF Event-Driven Logging
State transitions, button requests, ignored duplicate requests, floor progression, and queue updates (`Requests: [...]`) are reported via `ESP_LOGI` and `ESP_LOGW` strictly upon event occurrence, avoiding repetitive console spam.

---

## 6. Circuit Diagram & Media

### Circuit Schematic / Assembly
<img src="photos/image_2026-11-18_221703061.png" alt="Assembled Circuit" width="450">
<img src="photos/poza.jpeg" alt="Assembled Circuit" width="450"> 

### Video Demonstration
* **Video Demo Link**: [Watch Video Demonstration Here](https://youtu.be/cl6Y02WX4m4)
