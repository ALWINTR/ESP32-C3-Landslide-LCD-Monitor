# ESP32-C3 Landslide Early-Warning Soil Monitor

[![Platform: ESP32-C3](https://img.shields.io/badge/Platform-ESP32--C3-E7352C?style=flat-square&logo=espressif&logoColor=white)](https://github.com/ALWINTR/ESP32-C3-Landslide-LCD-Monitor)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue?style=flat-square)](LICENSE)

Low-cost soil-saturation landslide early-warning node powered by **ESP32-C3 SuperMini** featuring hardware I2C address auto-scanning, 16-sample ADC noise averaging with hysteresis latching, 16x2 I2C LCD telemetry, and an audible alarm driver.

## Hardware Pinout

| Component | ESP32-C3 GPIO | Details |
| :--- | :--- | :--- |
| Soil Moisture Sensor (`AOUT`) | `GPIO 0` (ADC) | 16-sample averaging, alert threshold `<= 3700`, hysteresis `+30` |
| 16x2 I2C LCD | `GPIO 8` (`SDA`), `GPIO 9` (`SCL`) | Automatic I2C address scan with fallback `4/5` |
| Alarm Buzzer | `GPIO 3` | Supports active DC buzzer or passive tone (`2.4 kHz`) |

Includes full engineering & student project guides (`Landslide_Detection_Project_Documentation.pdf`, `School_Landslide_Project_Guide.pdf`).
