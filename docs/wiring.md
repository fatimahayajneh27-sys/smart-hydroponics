# Hardware & Blynk Mapping

## Tank & Pump ESP32 (Reference / Supplementary Firmware)
| Component | Pin / Signal | Notes |
| :--- | :--- | :--- |
| Ultrasonic TRIG | GPIO 6 | Verify against your board revision |
| Ultrasonic ECHO | GPIO 7 | Use voltage divider if sensor is 5V logic |
| Pump Relay | GPIO 14 | Active-low by default (`RELAY_ACTIVE_LOW = true`) |
| Pump Status LED | GPIO 12 | Mirrors pump state |

## Blynk Virtual Pins (Tank & Pump Unit)
| Virtual Pin | Direction | Purpose |
| :--- | :--- | :--- |
| `V8` | ESP32 -> Blynk | Tank level percentage (0–100%) |
| `V9` | ESP32 -> Blynk | Tank ultrasonic distance (cm) |
| `V10` | Blynk -> ESP32 | Manual pump command (1 = ON, 0 = OFF) |
| `V11` | ESP32 -> Blynk | Actual pump state feedback |

## Blynk Events
- `tank_low_water`: Triggered when tank level drops below threshold or ultrasonic reading fails.
- Basin unit events (from `firmware/basin_esp32/basin_esp32.ino`): `low_water`, `sonar_low_water`, `high_water_temp`, `ph_alert`.

> Note: Update the Basin ESP32 pin table in this file once you confirm the exact GPIO numbers from your `basin_esp32.ino` file.
