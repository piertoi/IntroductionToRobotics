# Boss Rush — ESP32 16x2 LCD Arcade

**Course:** Introduction to Robotics (Unibuc Robotics, 2026–2027)  
**Assignment:** Homework #7 — Sensor Arcade  
**Platform:** ESP32 (Native ESP-IDF / C++)

A fast-paced, 2-lane boss-rush platformer built for a 16x2 character LCD using native **ESP-IDF**. Dodge multi-phase boss patterns with tilt-triggered invulnerability dashes, move smoothly at **sub-pixel precision** across character cells, and unleash a lane-clearing Ultimate Laser by covering a photoresistor.

---

## Game Design

### Concept
**Boss Rush** brings the high-intensity boss-fight loop inspired by classic run-and-gun titles like *Cuphead* onto a 16x2 character display. Instead of a repetitive endless runner, the player chooses between **three distinct bosses**, each featuring custom 2x2 graphics, unique projectiles, an enraged second phase, and a signature attack pattern (spread fireballs, telegraphed lane-wide lasers, and returning boomerangs).

### Gameplay
* **Objective:** Defeat the selected boss by reducing its HP to 0 before losing all 3 hearts.
* **Movement & Combat:** The two LCD rows act as upper and lower platforms. The player moves smoothly left/right across the arena (columns `2`–`12`), switches platforms up/down, and fires standard shots (`-`) at the 2x2 boss stationed on columns `14`–`15`.
* **Boss Progression:** Every boss enters **Phase 2** at 50% HP, changing its visual expression in CGRAM, increasing firing cadence, and accelerating projectiles.
* **Ultimate Mechanic:** Every **3 hits** landed on the boss grant **+1 Ult charge** (displayed in the bottom-left HUD as `U0`–`U4`). At **5 charges** (`U!` flashing), covering the photoresistor fires a lane-clearing laser beam (`=====`) that vaporizes incoming projectiles on that row and deals heavy damage (`8 HP`).
* **Game Flow:** `START` → `LEVEL SELECT` (with live 2x2 boss preview) → `PLAYING` → `VICTORY` (displays clear time in seconds) or `GAME OVER` (displays remaining boss HP) → instant return to `LEVEL SELECT`.

### Controls & Sensor Integration

| Input / Sensor | Type | Gameplay Role |
| :--- | :--- | :--- |
| **MPU6050 (IMU)** | Required Lab Sensor (I2C) | **Tilt Dash:** Tilting the board left or right triggers a rapid **2-cell (10 px) invulnerability dash** in that direction, allowing the player to phase through projectiles and boss lasers (auto-rearms when returned to level). |
| **Photoresistor (LDR)** | Required Lab Sensor (ADC1) | **Ultimate Trigger:** Auto-calibrates to ambient room lighting at the start of every match. Covering the sensor when the Ult meter is full (`5/5`) unleashes the Ultimate Laser. |
| **Analog Joystick** | Controller (ADC2) | **Movement:** Horizontal axis (`X`) moves the player smoothly pixel-by-pixel across cells; vertical axis (`Y`) switches between the top and bottom platforms. Also navigates the Level Select menu. |
| **Push Button** | Controller (GPIO) | **Fire & Confirm:** Holds for controlled auto-fire during combat; confirms selections and restarts after Victory / Game Over. |

### Feedback (Visual & Audio)
* **Visual States & Animations (Dynamic CGRAM):**
  * Player switches between standard sprite and dash sprite, bit-shifted in real time across two adjacent cells (`Slot 0` & `Slot 1`).
  * Player blinks during post-hit invulnerability frames (`1.2 s`).
  * Each 2x2 boss has **3 distinct visual states** loaded dynamically into `Slots 2–5`: *Phase 1*, *Phase 2 (Enraged)*, and *Hurt Flash*.
  * **Telegraphed Laser Attack (Level 2):** A flashing `!` warning appears on the targeted row before the boss fires its full-row `===` beam.
  * **HUD Indicator:** The Ult counter flashes between `!` and `*` when fully charged.
* **Audio Feedback (Non-Blocking PWM Buzzer):**
  * 10 distinct multi-note sound effects: menu tick, player shot, dash whoosh, ultimate laser sweep, boss laser warning alarm, boss laser blast, boomerang throw, damage taken, victory fanfare, and game-over melody.

### Screen Layout (16x2 LCD)

**Active Gameplay:**
```text
+----------------+
|♥3   -    🔥  [B|   Row 0: Heart + HP | Player bullet '-' | Boss projectile | Boss 2x2
|U!  [P]   ===[B|   Row 1: Ult Meter  | Player (1-2 cells)| Ult / Boss Beam | Boss 2x2
+----------------+
 01  2........13 1415
HUD    Arena     Boss
```

**Level Select Menu:**
```text
+----------------+
|SELECT LEVEL  [B|   Row 0: Menu title + Live 2x2 Boss Preview
|<2:LASER BOT> [B|   Row 1: Scrollable Boss Name (< >) + Boss Preview
+----------------+
```

---

## Bonus Features Implemented

This project goes beyond the minimum requirements with several advanced software, gameplay, and hardware enhancements:

1. **Advanced Graphics — Sub-Pixel Smooth Movement & Dynamic CGRAM:**
   * Standard 16x2 LCD games jump abruptly from column to column. This implementation tracks the player's horizontal position in pixels (`10`–`60 px`, 5 px per cell) and dynamically bit-shifts the 5×8 bitmap across **two adjacent CGRAM slots (`Slot 0` and `Slot 1`)** whenever the character sits between cells.
   * All 8 CGRAM slots are managed dynamically per level and combat state (player left/right split, 3 boss states × 3 bosses, level-specific projectiles, heart icon).
   * A **double-buffered differential renderer** (`lcd_buf` vs `lcd_prev`) writes only modified cells to the display, eliminating flicker and minimizing CPU overhead.
2. **Multiple Levels & Complex Boss Mechanics:**
   * **Level 1 — `1:INFERNO` (75 HP):** Fires fireballs across both lanes, adding staggered dual-lane volleys in Phase 2.
   * **Level 2 — `2:LASER BOT` (85 HP):** Fires plasma orbs and runs a dedicated 3-state laser AI (`IDLE` → `WARNING` with flashing `!` and alarm → `FIRING` lane-wide beam), pausing regular shots during the beam for fair dodging.
   * **Level 3 — `3:BOOMERANG` (90 HP):** Throws custom boomerang projectiles that travel to the left edge of the arena (`col 2`), wrap to the opposite row, and fly back toward the boss.
3. **Advanced Non-Blocking Audio Sequencer:**
   * Uses the ESP32 hardware `LEDC` PWM peripheral driven by a timestamp-based note sequencer (`updateBuzzer()`), delivering 10 distinct multi-note sound effects without ever blocking gameplay or sensor reads.
4. **Thoughtful Physical Design & Sensor Calibration:**
   * **Auto-Calibrating LDR:** Samples ambient room light (16-read average) at the start of every level and requires both a relative drop (`< 55%`) and a minimum delta (`≥ 250 ADC counts`) held for `100 ms`, preventing false triggers in bright or dim rooms.
   * **Clean Split-Side Breadboard Routing:** LCD data/control lines are routed exclusively along the top GPIO rail of the ESP32, leaving the bottom rail dedicated to I2C (`MPU6050`), `ADC2` (`Joystick`), push button, and buzzer—plus a fixed `1kΩ` contrast resistor instead of a bulky potentiometer for cleaner wiring.

---

## Hardware & Wiring

### Components
* 1× ESP32 DevKit
* 1× 16x2 Character LCD (HD44780, 4-bit parallel mode)
* 1× MPU6050 IMU Module (GY-521, I2C)
* 1× Photoresistor (LDR) + 1× `10kΩ` resistor (voltage divider)
* 1× Dual-Axis Analog Joystick
* 1× Tactile Push Button
* 1× Passive Buzzer
* 1× `1kΩ` resistor (LCD contrast `V0` to `GND`)
* 1× `220Ω` resistor (LCD backlight `A` to `5V`)
* Breadboard & jumper wires

### GPIO Pinout

| Component | Pin | ESP32 GPIO / Rail | Notes |
| :--- | :--- | :--- | :--- |
| **LCD 16x2** | `RS` / `E` | `GPIO 32` / `GPIO 33` | Top rail (clean parallel routing) |
| | `D4` – `D7` | `GPIO 25, 26, 27, 14` | 4-bit parallel data bus |
| | `VDD` / `VSS` / `RW` | `5V` / `GND` / `GND` | Write-only mode |
| | `V0` / `A` / `K` | `GND` (`1kΩ`) / `5V` (`220Ω`) / `GND` | Contrast & backlight |
| **MPU6050** | `SDA` / `SCL` | `GPIO 21` / `GPIO 22` | I2C Master (`0x68`, 100 kHz) |
| | `VCC` / `GND` | `3.3V` / `GND` | Powered from 3.3V rail |
| **Photoresistor** | Signal | `GPIO 34` (`ADC1_CH6`) | `3.3V` → LDR → `GPIO 34` → `10kΩ` → `GND` |
| **Joystick** | `VRX` / `VRY` | `GPIO 15` / `GPIO 4` | `ADC2_CH3` (X) & `ADC2_CH0` (Y) |
| | `VCC` / `GND` | `3.3V` / `GND` | **3.3V only** (ESP32 ADC limit) |
| **Push Button** | Signal / GND | `GPIO 18` / `GND` | Internal `GPIO_PULLUP_ENABLE` |
| **Buzzer** | `+` / `-` | `GPIO 19` / `GND` | `LEDC` PWM (10-bit, 50% duty) |

---

## Software Architecture

* **Non-Blocking 50 FPS Game Loop:** Runs on a `20 ms` FreeRTOS tick (`vTaskDelay(pdMS_TO_TICKS(20))`). All cooldowns, projectile speeds, dash durations, laser warnings, blinking effects, and buzzer notes are timed using microsecond timestamps from `esp_timer_get_time()`.
* **ESP-IDF Native Drivers:**
  * `driver/gpio.h` — custom 4-bit HD44780 LCD driver & debounced button input.
  * `driver/i2c_master.h` — new ESP-IDF v5 I2C master driver reading raw 16-bit accelerometer data from `MPU6050` (`0x3B`).
  * `esp_adc/adc_oneshot.h` — oneshot ADC1/ADC2 reads with `ADC_ATTEN_DB_12`.
  * `driver/ledc.h` — hardware PWM tone generation for the buzzer.

### Build & Flash

Using **PlatformIO (ESP-IDF framework)**:
```bash
pio run -t upload
pio device monitor
```

Or using native **ESP-IDF CLI**:
```bash
idf.py set-target esp32
idf.py build flash monitor
```

---

## Photos & Demo Video

### Breadboard Setup
<!-- Replace the paths below with your actual photos placed in a docs/ or assets/ folder -->
| Full Breadboard Setup | Controls & Sensors Close-Up |
| :---: | :---: |
| ![Full Setup](<img src="assets/setup_full.jpg" alt="Full Breadboard Setup" width="500">) | ![Sensors Close-Up](<img src="assets/setup_full.jpg" alt="Full Breadboard Setup" width="500">) |

| Gameplay (Sub-Pixel Movement & Boss) | Level Select Menu |
| :---: | :---: |
| ![Gameplay](<img src="assets/setup_full.jpg" alt="Full Breadboard Setup" width="500">) | ![Level Select](<img src="assets/setup_full.jpg" alt="Full Breadboard Setup" width="500">) |

### Demo Video
<!-- Replace the thumbnail and YouTube/Drive link below -->
[![Boss Rush Demo Video](assets/video_thumbnail.jpg)](https://youtu.be/YOUR_VIDEO_LINK_HERE)

> **Direct link:** [Watch Full Gameplay Demo (All 3 Bosses, Tilt Dash & LDR Ult)](https://youtu.be/YOUR_VIDEO_LINK_HERE)
