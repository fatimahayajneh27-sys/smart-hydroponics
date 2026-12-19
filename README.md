# HydroSmart — Dual-ESP32 Smart Hydroponics Monitoring & Control System

An IoT-based Deep Water Culture (DWC) hydroponic monitoring and automated water-circulation system built around a dual-ESP32 architecture with Blynk remote telemetry, local OLED displays, and safety lockout logic.

## System Architecture

The system separates sensing/local display from reservoir level monitoring and pump actuation:

- **Basin ESP32 (`firmware/basin_esp32/basin_esp32.ino`):** Reads environmental and nutrient-solution sensors, drives local OLED displays, triggers local alerts, and publishes telemetry to Blynk (`V0`–`V6`).
- **Tank & Pump ESP32 (`firmware/tank_esp32/tank_esp32.ino`):** Tracks external reservoir level via ultrasonic sensing, controls the pump relay with safety lockout logic, mirrors status via LED, and syncs with Blynk (`V8`–`V11`).

## Repository Structure

smart-hydroponics/
├── config/
│   └── secrets.h.example        # Template for Wi-Fi and Blynk credentials (keep secrets.h ignored)
├── docs/
│   ├── wiring.md                # GPIO pins, Blynk virtual pins, and alert events
│   ├── poster.jpeg              # System architecture and benefits poster
│   ├── prototype-overview1.jpg  # Full prototype setup (view 1)
│   ├── prototype-overview2.jpeg # Full prototype setup (view 2)
│   └── sensors-oled.jpg         # Close-up of sensors, OLED displays, and net pots
├── firmware/
│   ├── basin_esp32/
│   │   └── basin_esp32.ino
│   └── tank_esp32/
│       └── tank_esp32.ino
├── .gitignore
├── LICENSE
└── README.md

## Visuals & Demo

| Asset | Preview / Link |
| :--- | :--- |
| System Poster | ![HydroSmart Poster](docs/poster.jpeg) |
| Prototype Overview 1 | ![HydroSmart Prototype 1](docs/prototype-overview1.jpg) |
| Prototype Overview 2 | ![HydroSmart Prototype 2](docs/prototype-overview2.jpeg) |
| Sensors & OLED Displays | ![Sensors and OLED](docs/sensors-oled.jpg) |
| Walkthrough Video | [Watch Demo on YouTube](https://youtube.com/shorts/Nmr2veJIP9k?feature=share) |

## Hardware & Blynk Mapping

See [docs/wiring.md](docs/wiring.md) for the full pinout, relay polarity notes (`RELAY_ACTIVE_LOW`), and event definitions:

- **Basin Unit:** `V0`–`V6` (events: `low_water`, `sonar_low_water`, `high_water_temp`, `ph_alert`)
- **Tank & Pump Unit:** `V8` (level %), `V9` (distance cm), `V10` (manual pump command), `V11` (pump feedback); event: `tank_low_water`

## Setup & Configuration

1. Install the required ESP32 board support package and libraries (including Blynk and sensor/OLED drivers) in Arduino IDE.
2. Copy the credentials template and fill in your Wi-Fi SSID, password, and Blynk template/auth tokens locally (never commit `config/secrets.h`).
3. Flash `firmware/basin_esp32/basin_esp32.ino` to the basin controller and `firmware/tank_esp32/tank_esp32.ino` to the tank/pump controller.
4. Verify ultrasonic readings, relay switching polarity, and Blynk dashboard widgets before enabling automated cycles.

## License

This project is licensed under the [MIT License](LICENSE).
