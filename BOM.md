# Bill of Materials (BOM)
# IoT Water Quality Monitoring System — ESP32 + 4 Sensors
# Undergraduate Thesis — EEE
# ============================================================

| #  | Component                         | Specification / Model           | Qty | Phase | Purpose                          |
|----|-----------------------------------|---------------------------------|-----|-------|----------------------------------|
|  1 | ESP32 NodeMCU DevKit              | ESP32-WROOM-32 / 38-pin         |  1  | 1 & 2 | Core MCU + WiFi                  |
|  2 | DS18B20 Temperature Sensor        | Waterproof probe, 1-Wire        |  1  | 1 & 2 | Water temperature (°C)           |
|  3 | Analog pH Sensor Module           | SEN0161 or equivalent, BNC      |  1  | 1 & 2 | pH measurement (0–14)            |
|  4 | Turbidity Sensor Module           | SEN0189 (DFRobot) or equiv.     |  1  |   2   | Water clarity (NTU)              |
|  5 | TDS / Salinity Sensor Module      | Gravity TDS Sensor or equiv.    |  1  |   2   | Salinity estimation (ppt)        |
|  6 | 4.7kΩ Resistor                    | 1/4 W                           |  1  | 1 & 2 | DS18B20 pull-up resistor         |
|  7 | 10kΩ Resistor                     | 1/4 W                           |  4  |   2   | ADC input protection             |
|  8 | 100nF Ceramic Capacitor           | 50V                             |  4  |   2   | ADC line decoupling              |
|  9 | 5V 2A Power Supply (USB)          | 5V 2A micro-USB adapter         |  1  | 1 & 2 | Power for ESP32 + sensors        |
| 10 | Breadboard (full-size)            | 830 tie-point                   |  1  | 1 & 2 | Prototyping                      |
| 11 | Jumper Wires                      | M-M / M-F assorted              | 40  | 1 & 2 | Sensor connections               |
| 12 | USB to Micro-USB / USB-C cable    | Data-capable cable              |  1  | 1 & 2 | Programming & serial monitor     |
| 13 | Waterproof Enclosure (optional)   | IP65 ABS project box            |  1  |   2   | Field deployment housing         |
| 14 | Laptop / PC                        | Any OS                          |  1  | 1 & 2 | Arduino IDE + Node-RED server    |
| 15 | WiFi Router                        | 2.4 GHz                         |  1  | 1 & 2 | Local network for MQTT           |

# ── Sensor Specifications ─────────────────────────────────────────────────────

# DS18B20 (Temperature)
#   - Range     : -55°C to +125°C
#   - Accuracy  : ±0.5°C
#   - Interface : 1-Wire (single GPIO + 4.7kΩ pull-up)
#   - Supply    : 3.0–5.5V

# pH Sensor Module (SEN0161 or similar)
#   - Range     : 0–14 pH
#   - Accuracy  : ±0.1 pH
#   - Interface : Analog voltage output (0–3.3V for ESP32)
#   - Supply    : 5V (signal compatible with 3.3V ADC via resistor divider)
#   ⚠ Requires two-point calibration with pH 4.0 and pH 7.0 buffer solutions

# Turbidity Sensor (SEN0189 or similar)
#   - Range     : 0–3000 NTU
#   - Output    : Analog voltage (0–4.5V) — use resistor divider for ESP32
#   - Supply    : 5V

# TDS Sensor (Gravity or similar)
#   - Range     : 0–1000 ppm TDS
#   - Output    : Analog voltage
#   - Supply    : 3.3–5V
#   Note: TDS → Salinity conversion: salinity(ppt) ≈ TDS(ppm) / 640

# ── Cost Estimate (Bangladesh market) ────────────────────────────────────────
#
#   ESP32 NodeMCU          ~450–550 BDT
#   DS18B20 (waterproof)   ~150–200 BDT
#   pH Sensor Module       ~800–1200 BDT
#   Turbidity Sensor       ~500–700  BDT
#   TDS Sensor             ~400–600  BDT
#   Misc (R, C, wires)     ~150      BDT
#   Breadboard             ~100      BDT
#   Power supply           ~200      BDT
#   ────────────────────────────────────
#   Total (approx.)    ~2,750–3,700 BDT
