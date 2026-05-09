# 🐟 IoT Water Quality Monitoring System
### For Efficient Fish Production — Undergraduate Thesis

> **Department of EEE** | ESP32 NodeMCU · MQTT · Node-RED · Web Dashboard  
> Real-time monitoring of Temperature, pH, Turbidity & Salinity with visual alerting

---

## 📋 Abstract

This project presents an IoT-based system for real-time monitoring of water quality parameters critical to fish production. An ESP32 NodeMCU reads data from four sensors (temperature, pH, turbidity, and salinity) and transmits it via the MQTT protocol to a Node-RED server running on a local PC. A browser-based web dashboard provides live visualization with colour-coded alerts when any parameter falls outside the safe range for fish farming.

---

## 🗂️ Repository Structure

```
water-quality-monitor/
│
├── src/
│   ├── phase1_temp_ph/
│   │   └── phase1_temp_ph.ino        # April 2021 — Temperature + pH prototype
│   └── phase2_full/
│       └── water_quality_monitor.ino # November 2021 — All 4 sensors (final)
│
├── node-red/
│   └── water_quality_flow.json       # Node-RED flow export (import directly)
│
├── dashboard/
│   └── index.html                    # Standalone web dashboard (MQTT over WS)
│
├── config/
│   └── mqtt_config.conf              # MQTT broker & topic reference
│
└── docs/
    ├── BOM.md                        # Bill of Materials + cost estimate
    └── diagrams/
        └── schematic.md              # Circuit connections + block diagram
```

---

## 📅 Development Timeline

| Phase | Date | What was built |
|---|---|---|
| **Phase 1** | April 2021 | ESP32 + DS18B20 + pH sensor → MQTT → Node-RED gauges |
| **Phase 2** | November 2021 | Added Turbidity + TDS/Salinity sensors + custom web dashboard with alerts |

---

## ⚙️ Hardware

| Component | Model | Purpose |
|---|---|---|
| ESP32 NodeMCU | ESP32-WROOM-32 | Core MCU + WiFi |
| Temperature Sensor | DS18B20 (waterproof probe) | Water temperature |
| pH Sensor Module | SEN0161 or equivalent | pH level (0–14) |
| Turbidity Sensor | SEN0189 or equivalent | Water clarity (NTU) |
| TDS/Salinity Sensor | Gravity TDS Sensor | Salinity estimation (ppt) |

> 📄 Full component list with quantities and BDT prices: [`docs/BOM.md`](docs/BOM.md)

---

## 🔌 Pin Connections (Quick Reference)

| ESP32 Pin | GPIO | Sensor |
|---|---|---|
| D4 | GPIO4 | DS18B20 DATA (+ 4.7kΩ pull-up to 3.3V) |
| GPIO34 | ADC1_CH6 | pH module analog output (via voltage divider) |
| GPIO35 | ADC1_CH7 | Turbidity sensor analog output (via voltage divider) |
| GPIO32 | ADC1_CH4 | TDS/Salinity sensor analog output |

> ⚠️ pH and Turbidity modules output up to 5V. Use a 10kΩ/20kΩ resistor divider to bring signal to ≤ 3.3V before connecting to the ESP32 ADC.

> 📐 Full schematic + block diagram: [`docs/diagrams/schematic.md`](docs/diagrams/schematic.md)

---

## 📡 MQTT Topics

| Topic | Publisher | Payload | Retained |
|---|---|---|---|
| `fish/water/temperature` | ESP32 | float string, °C | ✓ |
| `fish/water/ph` | ESP32 | float string, 0–14 | ✓ |
| `fish/water/turbidity` | ESP32 | float string, NTU | ✓ |
| `fish/water/salinity` | ESP32 | float string, ppt | ✓ |
| `fish/water/all` | ESP32 | JSON (all params + alerts) | ✓ |

**Combined JSON payload (`fish/water/all`):**
```json
{
  "temperature": "27.50",
  "ph":          "7.20",
  "turbidity":   "12.30",
  "salinity":    "1.200",
  "sample_no":   42,
  "uptime_s":    210,
  "alert_temp":  false,
  "alert_ph":    false,
  "alert_turb":  false,
  "alert_sal":   false
}
```

---

## 🐠 Ideal Water Parameters (Freshwater Fish Farming)

| Parameter | Ideal Range | Unit |
|---|---|---|
| Temperature | 25 – 30 | °C |
| pH | 6.5 – 8.5 | — |
| Turbidity | < 25 | NTU |
| Salinity | 0 – 5 | ppt |

---

## 🚀 Getting Started

### 1. Flash the ESP32

1. Install [Arduino IDE 2.x](https://www.arduino.cc/en/software)
2. Add ESP32 board support:
   - **File → Preferences → Additional Boards Manager URLs:**
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
3. Install required libraries (Library Manager):
   - `PubSubClient` by Nick O'Leary
   - `ArduinoJson` by Benoit Blanchon
   - `DallasTemperature` by Miles Burton
   - `OneWire` by Jim Studt
4. Open `src/phase2_full/water_quality_monitor.ino`
5. Update WiFi credentials and MQTT broker IP, then upload.

### 2. Set Up the MQTT Broker (Mosquitto on PC)

```bash
# Install Mosquitto (Windows/Linux/macOS)
# https://mosquitto.org/download/

# Start the broker
mosquitto -v
```

### 3. Import Node-RED Flow

1. Install [Node-RED](https://nodered.org/docs/getting-started/local)
2. Install the dashboard palette:
   ```
   Menu → Manage Palette → Install → node-red-dashboard
   ```
3. Import `node-red/water_quality_flow.json` via **Menu → Import**
4. Deploy and open `http://localhost:1880/ui`

### 4. Open the Web Dashboard

Open `dashboard/index.html` in any browser.
- Connects to the public HiveMQ broker by default
- For local broker, update `BROKER` in the script to `ws://192.168.1.X:9001`

---

## 🌐 System Architecture

```
[Fish Pond / Tank]
  DS18B20 · pH Probe · Turbidity · TDS Probe
        │ (analog + 1-Wire)
        ▼
  ESP32 NodeMCU
  → Reads every 5s (15-sample ADC average)
  → Checks thresholds, sets alert flags
  → Publishes JSON to fish/water/all
        │ MQTT TCP (port 1883)
        ▼
  Mosquitto MQTT Broker (local PC)
        │
   ┌────┴────┐
   ▼         ▼
Node-RED    Web Dashboard (browser)
Gauges      4 sensor cards + trend chart
CSV log     Colour-coded alert banner
```

---

## 📚 Libraries & Tools

- [ESP32 Arduino Core](https://github.com/espressif/arduino-esp32)
- [PubSubClient](https://github.com/knolleary/pubsubclient)
- [ArduinoJson](https://arduinojson.org/)
- [DallasTemperature](https://github.com/milesburton/Arduino-Temperature-Control-Library)
- [Node-RED](https://nodered.org/) + [node-red-dashboard](https://flows.nodered.org/node/node-red-dashboard)
- [Eclipse Mosquitto](https://mosquitto.org/) — local MQTT broker
- [HiveMQ Public Broker](https://www.hivemq.com/public-mqtt-broker/) — for testing

---

## 📝 License

Open-source for academic and educational use.

---

*Undergraduate Thesis Project — Department of EEE*  
*IoT Based Water Quality Monitoring and Control System for Efficient Fish Production*
