# IoT Smart Facility Access & Fire-Safety Control System (ESP32)

A real-time embedded access control, environmental telemetry, and fire-safety supervision prototype built on the **ESP32-WROOM-32**. The system combines deterministic **Finite State Machine (FSM)** logic, native register-level **50Hz PWM** barrier actuation, multi-sensor monitoring, and a zero-dependency **Web SCADA/HMI Dashboard** for live monitoring and remote override.

*(Demo video and hardware setup photos coming soon)*

---

## Key Engineering Features

* **Deterministic Finite State Machine (FSM):** Manages `STATE_CLOSED`, `STATE_OPEN_MOTION`, `STATE_OPEN_MANUAL`, `STATE_CLOSING_WARN`, and `STATE_FIRE_ALARM` cleanly using non-blocking `millis()` scheduling.
* **Safety-First Fire Evacuation Override:** High-priority flame sensor detection immediately overrides normal operation, raises the barrier arm to `140°` for evacuation, flashes warning signals, and triggers the acoustic alarm.
* **Native 50Hz `ledc` PWM with Smooth Ramp:** Drives the SG90 barrier servo using built-in ESP32 hardware PWM timers (`500µs–2400µs` pulse width) with a non-blocking acceleration ramp (`2°` every `12ms`) to prevent mechanical jerk and voltage brownouts.
* **Zero-Library DHT11 Bit-Banging:** Reads temperature and humidity directly via microsecond pulse-width timing (`pulseIn`) with 8-bit checksum validation.
* **Embedded Web SCADA/HMI Interface:** Serves a responsive dark-mode dashboard directly from ESP32 `PROGMEM`, polling plain-text CSV telemetry (`/api/status`) every `800ms` to animate the barrier arm, traffic signal, live HTML5 `<canvas>` rolling chart, and timestamped event log without page reloads.

---

## Hardware Bill of Materials & Pinout

| Component | Function | ESP32 GPIO Pin | Power Rail |
| :--- | :--- | :--- | :--- |
| **SG90 Micro Servo** | Access Barrier Actuator (PWM) | `GPIO 13` | `5V (VIN)` |
| **HC-SR505 PIR Sensor** | Vehicle / Approach Motion Detection | `GPIO 19` | `5V (VIN)` (3.3V Logic Out) |
| **IR Flame Sensor (`D0`)** | High-Priority Fire Detection (Active-LOW) | `GPIO 18` | `3.3V` |
| **DHT11 Sensor** | Ambient Temperature & Humidity | `GPIO 4` | `3.3V` |
| **Traffic Light Module** | Access Signaling (Red / Yellow / Green) | `GPIO 25, 26, 27` | `GND` Common |
| **Active/Passive Buzzer** | Audible Fire Evacuation Alarm | `GPIO 23` | `GND` Common |
| **Blue Status LED** | Wi-Fi Connection Indicator (`220Ω` resistor) | `GPIO 2` | `GND` Common |
| **Green Status LED** | System Secure / Normal (`220Ω` resistor) | `GPIO 5` | `GND` Common |
| **Yellow Status LED** | Thermal Warning `> 30°C` (`220Ω` resistor) | `GPIO 16` | `GND` Common |
| **Red Status LED** | Fire Override Active (`220Ω` resistor) | `GPIO 17` | `GND` Common |

---

## Quick Start

1. Open `facility_scada_esp32.ino` in **Arduino IDE** (with the **ESP32 Board Package** installed).
2. Update your local Wi-Fi credentials at the top of the sketch:
   ```cpp
   const char* ssid = "YOUR_WIFI_NAME";
   const char* password = "YOUR_WIFI_PASSWORD";
   ```
3. Select **ESP32 Dev Module** and click **Upload** *(temporarily disconnect `GPIO 2` or hold the `BOOT` button during flashing if required by your board)*.
4. Open **Serial Monitor (`115200` baud)** to view the assigned local IP address and open it in any mobile or desktop browser.
