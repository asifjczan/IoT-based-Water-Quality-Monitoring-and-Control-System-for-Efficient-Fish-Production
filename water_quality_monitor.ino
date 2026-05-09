/*
 * ============================================================
 *  IoT Water Quality Monitoring System — Phase 2 (Final)
 *  Date       : November 2021
 *  Board      : ESP32 NodeMCU
 *  Sensors    : DS18B20 · pH Analog · Turbidity · Salinity (TDS)
 *  Backend    : MQTT → Node-RED (local PC) → Web Dashboard
 *  Author     : [Your Name]
 *  Department : EEE (Undergraduate Thesis — Final Defence)
 * ============================================================
 *
 *  Thesis: IoT Based Water Quality Monitoring and Control
 *          System for Efficient Fish Production
 *
 *  MQTT Topics Published (all retained):
 *    fish/water/temperature   → float °C
 *    fish/water/ph            → float 0–14
 *    fish/water/turbidity     → float NTU
 *    fish/water/salinity      → float ppt
 *    fish/water/all           → JSON (all parameters)
 *
 *  Ideal Ranges for Fish Farming (Freshwater):
 *    Temperature : 25–30 °C
 *    pH          : 6.5–8.5
 *    Turbidity   : < 25 NTU
 *    Salinity    : 0–5 ppt (freshwater)
 */

#include <WiFi.h>
#include <PubSubClient.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <ArduinoJson.h>

// ── WiFi ────────────────────────────────────────────────────
const char* WIFI_SSID     = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// ── MQTT (Node-RED on local PC) ─────────────────────────────
const char* MQTT_BROKER   = "192.168.1.X";   // Your PC's local IP
const int   MQTT_PORT     = 1883;
const char* MQTT_CLIENT   = "ESP32_WaterMon_Final";

const char* TOPIC_TEMP    = "fish/water/temperature";
const char* TOPIC_PH      = "fish/water/ph";
const char* TOPIC_TURB    = "fish/water/turbidity";
const char* TOPIC_SAL     = "fish/water/salinity";
const char* TOPIC_ALL     = "fish/water/all";

// ── Pin Definitions ─────────────────────────────────────────
#define ONE_WIRE_BUS      4   // DS18B20 data             (GPIO4)
#define PH_ANALOG_PIN    34   // pH module analog out      (ADC1_CH6)
#define TURBIDITY_PIN    35   // Turbidity sensor analog   (ADC1_CH7)
#define TDS_PIN          32   // TDS/Salinity sensor       (ADC1_CH4)

// ── Calibration Constants ────────────────────────────────────
// pH
#define PH_V_AT_PH7     2.50  // Voltage at pH 7 — calibrate with buffer
#define PH_SLOPE        3.50  // mV/pH unit — adjust after calibration
#define PH_OFFSET       0.00

// Turbidity (SEN0189 or similar)
// Voltage vs NTU is roughly inverse linear:
//   NTU = -1120.4 * V^2 + 5742.3 * V - 4352.9  (from datasheet curve fit)
// Values valid for 2.5–4.2V range

// TDS / Salinity
#define TDS_VREF          3.3     // ESP32 ADC reference voltage
#define TDS_FACTOR        0.5     // Conversion factor (adjust per probe)
// TDS (ppm) → Salinity (ppt): salinity ≈ TDS / 640  (NaCl approximation)

// ── Sampling ─────────────────────────────────────────────────
#define SAMPLE_INTERVAL   5000    // ms between publishes
#define ADC_SAMPLES       15      // Readings to average per sensor

// ── Thresholds (for serial warning — dashboard handles visual alerts) ──
#define TEMP_MIN   25.0
#define TEMP_MAX   30.0
#define PH_MIN      6.5
#define PH_MAX      8.5
#define TURB_MAX   25.0
#define SAL_MAX     5.0

OneWire           oneWire(ONE_WIRE_BUS);
DallasTemperature tempSensor(&oneWire);
WiFiClient        wifiClient;
PubSubClient      mqtt(wifiClient);

unsigned long lastSample = 0;
int           readCount  = 0;

// ════════════════════════════════════════════════════════════
void setup() {
  Serial.begin(115200);
  Serial.println("\n\n=== IoT Water Quality Monitor (Final) ===");
  Serial.println("    Undergraduate Thesis — EEE\n");

  tempSensor.begin();
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);

  connectWiFi();
  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt.setBufferSize(512);
  connectMQTT();

  Serial.println("\n[Boot] All systems ready. Sampling every 5s...\n");
  Serial.println("  Parameter     | Value  | Range Check");
  Serial.println("  ─────────────────────────────────────");
}

// ════════════════════════════════════════════════════════════
void loop() {
  if (WiFi.status() != WL_CONNECTED) connectWiFi();
  if (!mqtt.connected())             connectMQTT();
  mqtt.loop();

  if (millis() - lastSample >= SAMPLE_INTERVAL) {
    lastSample = millis();
    readCount++;

    float temp = readTemperature();
    float ph   = readPH();
    float turb = readTurbidity();
    float sal  = readSalinity();

    printSerialReadings(temp, ph, turb, sal);
    publishAll(temp, ph, turb, sal);
  }
}

// ── Sensor: Temperature (DS18B20) ────────────────────────────
float readTemperature() {
  tempSensor.requestTemperatures();
  float t = tempSensor.getTempCByIndex(0);
  return (t == DEVICE_DISCONNECTED_C) ? -999.0 : t;
}

// ── Sensor: pH (Analog pH module) ────────────────────────────
float readPH() {
  long sum = 0;
  for (int i = 0; i < ADC_SAMPLES; i++) {
    sum += analogRead(PH_ANALOG_PIN);
    delay(8);
  }
  float voltage = (sum / (float)ADC_SAMPLES) * (3.3 / 4095.0);
  float ph = 7.0 + ((PH_V_AT_PH7 - voltage) / PH_SLOPE) + PH_OFFSET;
  return constrain(ph, 0.0, 14.0);
}

// ── Sensor: Turbidity (SEN0189 or equivalent) ────────────────
float readTurbidity() {
  long sum = 0;
  for (int i = 0; i < ADC_SAMPLES; i++) {
    sum += analogRead(TURBIDITY_PIN);
    delay(8);
  }
  float voltage = (sum / (float)ADC_SAMPLES) * (3.3 / 4095.0);
  // Curve fit from DFRobot SEN0189 datasheet (valid 2.5–4.2V)
  float ntu = -1120.4f * voltage * voltage
              + 5742.3f * voltage
              - 4352.9f;
  return max(0.0f, ntu);
}

// ── Sensor: Salinity via TDS probe ───────────────────────────
float readSalinity() {
  long sum = 0;
  for (int i = 0; i < ADC_SAMPLES; i++) {
    sum += analogRead(TDS_PIN);
    delay(8);
  }
  float voltage   = (sum / (float)ADC_SAMPLES) * (TDS_VREF / 4095.0);
  // TDS (ppm) = (133.42 * V^3 - 255.86 * V^2 + 857.39 * V) * TDS_FACTOR
  float tds_ppm   = (133.42f * pow(voltage, 3)
                   - 255.86f * pow(voltage, 2)
                   + 857.39f * voltage) * TDS_FACTOR;
  float salinity  = tds_ppm / 640.0f;   // ppt (NaCl approximation)
  return max(0.0f, salinity);
}

// ── MQTT Publish ─────────────────────────────────────────────
void publishAll(float temp, float ph, float turb, float sal) {
  // Individual topics
  publishFloat(TOPIC_TEMP, temp);
  publishFloat(TOPIC_PH,   ph);
  publishFloat(TOPIC_TURB, turb);
  publishFloat(TOPIC_SAL,  sal);

  // Combined JSON to fish/water/all
  StaticJsonDocument<256> doc;
  doc["temperature"] = serialized(String(temp, 2));
  doc["ph"]          = serialized(String(ph,   2));
  doc["turbidity"]   = serialized(String(turb, 2));
  doc["salinity"]    = serialized(String(sal,  3));
  doc["sample_no"]   = readCount;
  doc["uptime_s"]    = millis() / 1000;

  // Alert flags (processed by dashboard for visual alerts)
  doc["alert_temp"] = (temp < TEMP_MIN || temp > TEMP_MAX);
  doc["alert_ph"]   = (ph   < PH_MIN   || ph   > PH_MAX);
  doc["alert_turb"] = (turb > TURB_MAX);
  doc["alert_sal"]  = (sal  > SAL_MAX);

  char buf[256];
  serializeJson(doc, buf);
  mqtt.publish(TOPIC_ALL, buf, true);   // retained
}

void publishFloat(const char* topic, float val) {
  char buf[16];
  dtostrf(val, 1, 2, buf);
  mqtt.publish(topic, buf, true);
}

// ── Serial Monitor Print ──────────────────────────────────────
void printSerialReadings(float temp, float ph, float turb, float sal) {
  Serial.printf("  #%-5d Temp  : %6.2f °C   %s\n", readCount, temp,
    (temp < TEMP_MIN || temp > TEMP_MAX) ? "⚠  OUT OF RANGE" : "✓  OK");
  Serial.printf("         pH    : %6.2f      %s\n", ph,
    (ph < PH_MIN || ph > PH_MAX)         ? "⚠  OUT OF RANGE" : "✓  OK");
  Serial.printf("         Turb  : %6.2f NTU  %s\n", turb,
    (turb > TURB_MAX)                    ? "⚠  OUT OF RANGE" : "✓  OK");
  Serial.printf("         Sal   : %6.3f ppt  %s\n", sal,
    (sal  > SAL_MAX)                     ? "⚠  OUT OF RANGE" : "✓  OK");
  Serial.println("  ─────────────────────────────────────");
}

// ── WiFi & MQTT ───────────────────────────────────────────────
void connectWiFi() {
  Serial.printf("[WiFi] Connecting to %s", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.printf("\n[WiFi] Connected. IP: %s\n", WiFi.localIP().toString().c_str());
}

void connectMQTT() {
  while (!mqtt.connected()) {
    Serial.print("[MQTT] Connecting to Node-RED...");
    if (mqtt.connect(MQTT_CLIENT)) {
      Serial.println(" Connected.");
    } else {
      Serial.printf(" Failed (rc=%d). Retry in 3s\n", mqtt.state());
      delay(3000);
    }
  }
}
