# HydroSmart — Dual-ESP32 Smart Hydroponics System

IoT-based Deep Water Culture (DWC) hydroponics monitoring and control system built as part of the DOT Jordan Sustainable Digital Agriculture program (Nov 2026).

## Architecture
- **Basin ESP32 (`firmware/basin_esp32/basin_esp32.ino`):** Reads water temperature (DS18B20), air temperature & humidity (DHT22), ambient light (BH1750), water level/distance (analog + ultrasonic), and pH; drives dual OLED displays (`WATER`/`AIR` and `NORMAL`/`WARNING` status), buzzer, LED alerts, and Blynk telemetry (`V0`–`V6`).
- **Tank & Pump ESP32 (`firmware/tank_esp32/tank_esp32.ino`):** Monitors tank level/distance via ultrasonic, controls pump relay/LED with low-level lockout protection, and syncs with Blynk (`V8`–`V11`). *Note: This firmware is a reference/supplementary implementation added to complete the repository architecture, as the original tank-unit sketch was not available.*
- **Configuration Template (`config/secrets.example.h`):** Placeholder definitions for Wi-Fi credentials and Blynk template/auth tokens.

## Security & Credentials
Real Wi-Fi SSIDs, passwords, and Blynk tokens are excluded from this repository. Copy `config/secrets.example.h` to your local environment and supply your own values before flashing.

## Repository Structure
```text
smart-hydroponics/
├── config/
│   └── secrets.example.h
├── firmware/
│   ├── basin_esp32/
│   │   └── basin_esp32.ino
│   └── tank_esp32/
│       └── tank_esp32.ino
└── README.md
```

## Notes Before Deployment
- Verify GPIO assignments, sensor calibration values (especially pH and water-level curves), and relay active level (`ACTIVE_LOW` vs `ACTIVE_HIGH`) against your physical wiring.
- Ensure matching Blynk Event codes are configured in your template (`low_water`, `sonar_low_water`, `high_water_temp`, `ph_alert`, and `tank_low_water`).
