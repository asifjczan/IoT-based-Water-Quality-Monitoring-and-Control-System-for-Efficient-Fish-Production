# Circuit Schematic — IoT Water Quality Monitor
# ESP32 NodeMCU + DS18B20 + pH + Turbidity + TDS Sensors
# Undergraduate Thesis — EEE
# ============================================================

## 1. POWER RAILS
# ─────────────────────────────────────────────────────────────
#  5V USB → ESP32 VIN (onboard 3.3V LDO provides logic power)
#  ESP32 3V3 → TDS sensor VCC
#  5V rail  → pH module VCC, Turbidity module VCC
#  ⚠ pH and Turbidity sensor outputs are 0–5V range.
#    Use a resistor divider (10kΩ / 20kΩ) to bring to 0–3.3V
#    before connecting to ESP32 ADC pins.

## 2. DS18B20 — TEMPERATURE (1-Wire)
# ─────────────────────────────────────────────────────────────
#
#  DS18B20 Pin   →  Connection
#  ────────────────────────────────────────────────
#  VDD (Red)     →  3V3
#  GND (Black)   →  GND
#  DATA (Yellow) →  GPIO4  +  4.7kΩ pull-up to 3V3
#
#  ESP32         →  GPIO4  (ONE_WIRE_BUS)

## 3. pH SENSOR MODULE
# ─────────────────────────────────────────────────────────────
#
#  pH Board  →  Connection
#  ──────────────────────────────────────────────────────────
#  VCC       →  5V
#  GND       →  GND
#  Po (out)  →  Voltage divider → ESP32 GPIO34 (ADC1_CH6)
#
#  Voltage divider for 5V → 3.3V level shift:
#    Po ──[ 10kΩ ]──┬──[ 20kΩ ]── GND
#                   └── GPIO34
#
#  Calibration: Measure ADC at pH 7.0 buffer → set V_AT_PH7
#               Measure ADC at pH 4.0 buffer → compute PH_SLOPE

## 4. TURBIDITY SENSOR (SEN0189)
# ─────────────────────────────────────────────────────────────
#
#  Sensor Pin  →  Connection
#  ──────────────────────────────────────────────────────────
#  VCC (+)     →  5V
#  GND (-)     →  GND
#  Signal      →  Voltage divider → ESP32 GPIO35 (ADC1_CH7)
#
#  Same 10kΩ/20kΩ divider as pH sensor

## 5. TDS / SALINITY SENSOR
# ─────────────────────────────────────────────────────────────
#
#  Sensor Pin  →  Connection
#  ──────────────────────────────────────────────────────────
#  VCC         →  3V3
#  GND         →  GND
#  A (analog)  →  ESP32 GPIO32 (ADC1_CH4) — direct (3.3V native)

## 6. FULL PIN MAP
# ─────────────────────────────────────────────────────────────
#
#  ┌────────────┬─────────┬──────────────────────────────────┐
#  │ ESP32 Pin  │ GPIO #  │ Connected To                     │
#  ├────────────┼─────────┼──────────────────────────────────┤
#  │ D4 / GPIO4 │   4     │ DS18B20 DATA (+ 4.7kΩ pull-up)  │
#  │ GPIO34     │  34     │ pH sensor out (via divider)      │
#  │ GPIO35     │  35     │ Turbidity out (via divider)      │
#  │ GPIO32     │  32     │ TDS sensor analog out            │
#  │ 3V3        │   —     │ DS18B20 VDD, TDS VCC             │
#  │ VIN (5V)   │   —     │ pH VCC, Turbidity VCC            │
#  │ GND        │   —     │ All sensor GND                   │
#  └────────────┴─────────┴──────────────────────────────────┘

## 7. SYSTEM BLOCK DIAGRAM (ASCII)
# ─────────────────────────────────────────────────────────────
#
#   ┌──────────────────────────────────────────────────────┐
#   │                  Fish Pond / Tank                    │
#   │                                                      │
#   │  [DS18B20]  [pH Probe]  [Turbidity]  [TDS Probe]    │
#   │      │           │           │            │          │
#   └──────┼───────────┼───────────┼────────────┼──────────┘
#          │  1-Wire   │  Analog   │  Analog    │  Analog
#          ▼           ▼           ▼            ▼
#   ┌─────────────────────────────────────────────────────┐
#   │              ESP32 NodeMCU                          │
#   │   GPIO4     GPIO34      GPIO35       GPIO32         │
#   │                                                     │
#   │   Reads sensors every 5s                           │
#   │   Averages 15 ADC samples per sensor               │
#   │   Checks thresholds, sets alert flags              │
#   │   Publishes JSON → MQTT                            │
#   └──────────────────────┬──────────────────────────────┘
#                          │ MQTT TCP (port 1883)
#                          │ fish/water/all (JSON, retained)
#                          ▼
#   ┌──────────────────────────────────────────────────────┐
#   │        MQTT Broker (Mosquitto on local PC)           │
#   │        or public HiveMQ broker                      │
#   └──────────────────────┬───────────────────────────────┘
#                          │
#            ┌─────────────┴──────────────┐
#            ▼                            ▼
#   ┌──────────────────┐      ┌──────────────────────────┐
#   │  Node-RED        │      │  Web Dashboard           │
#   │  (local PC)      │      │  (index.html, browser)   │
#   │  Gauges, Chart,  │      │  4 sensor cards,         │
#   │  CSV logging,    │      │  trend chart,            │
#   │  Alert text      │      │  visual alert banner     │
#   └──────────────────┘      └──────────────────────────┘

## 8. IDEAL WATER PARAMETERS FOR FISH FARMING
# ─────────────────────────────────────────────────────────────
#
#  Parameter    │ Ideal Range        │ Critical Limit
#  ─────────────┼────────────────────┼─────────────────
#  Temperature  │ 25 – 30 °C         │ < 20 or > 35 °C
#  pH           │ 6.5 – 8.5          │ < 5.0 or > 9.5
#  Turbidity    │ < 25 NTU           │ > 50 NTU
#  Salinity     │ 0 – 5 ppt (fresh)  │ > 10 ppt
