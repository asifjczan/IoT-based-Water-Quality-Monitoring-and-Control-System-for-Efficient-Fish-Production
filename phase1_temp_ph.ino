/*
 * ============================================================
 *  Water Quality Monitor — Phase 1 Prototype
 *  Date       : April 2021
 *  Board      : ESP32 NodeMCU
 *  Sensors    : DS18B20 (Temperature) + pH Sensor (Analog)
 *  Backend    : MQTT → Node-RED (local PC)
 *  Author     : [Your Name]
 *  Department : EEE (Undergraduate Thesis)
 * ============================================================
 *
 *  This was the initial prototype used to validate the MQTT
 *  pipeline and Node-RED visualization before full sensor
 *  integration in Phase 2 (November 2021).
 *
 *  MQTT Topics Published:
 *    fish/water/temperature   → float, °C
 *    fish/water/ph            → float, 0–14
 */

#include <WiFi.h>
#include <PubSubClient.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <ArduinoJson.h>

// ── WiFi ────────────────────────────────────────────────────
const char* WIFI_SSID     = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// ── MQTT (Node-RED running on local PC) ─────────────────────
const char* MQTT_BROKER   = "192.168.1.X";   // Replace with your PC's local IP
const int   MQTT_PORT     = 1883;
const char* MQTT_CLIENT   = "ESP32_WaterMon_Phase1";

const char* TOPIC_TEMP    = "fish/water/temperature";
const char* TOPIC_PH      = "fish/water/ph";
const char* TOPIC_STATUS  = "fish/water/status";

// ── Pin Definitions ─────────────────────────────────────────
#define ONE_WIRE_BUS  4     // DS18B20 data pin (GPIO4)
#define PH_ANALOG_PIN 34    // pH sensor analog output (ADC1_CH6)

// ── pH Calibration ──────────────────────────────────────────
// Calibrate using buffer solutions (pH 4.0 and pH 7.0)
// Measure ADC reading at each known pH and adjust below:
#define PH_OFFSET      0.00   // Adjust after calibration
#define PH_SLOPE       3.5    // mV per pH unit (nominal)
// Linear mapping: pH = 7 - ((voltage - V_at_pH7) / slope)
// V_at_pH7 is the ADC voltage when probe reads pH 7.0
#define V_AT_PH7       2.50   // Volts — adjust after calibration

// ── Sampling ────────────────────────────────────────────────
#define SAMPLE_INTERVAL_MS  5000    // Publish every 5 seconds
#define PH_SAMPLES          10      // Average over 10 ADC readings

OneWire           oneWire(ONE_WIRE_BUS);
DallasTemperature tempSensor(&oneWire);
WiFiClient        wifiClient;
PubSubClient      mqtt(wifiClient);

unsigned long lastSample = 0;

// ════════════════════════════════════════════════════════════
void setup() {
  Serial.begin(115200);
  Serial.println("\n[Boot] Water Quality Monitor — Phase 1");

  tempSensor.begin();
  analogReadResolution(12);        // ESP32: 12-bit ADC (0–4095)
  analogSetAttenuation(ADC_11db);  // Full 0–3.3V range

  connectWiFi();
  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  connectMQTT();

  Serial.println("[Boot] Ready. Publishing every 5s...\n");
}

// ════════════════════════════════════════════════════════════
void loop() {
  if (WiFi.status() != WL_CONNECTED) connectWiFi();
  if (!mqtt.connected())             connectMQTT();
  mqtt.loop();

  if (millis() - lastSample >= SAMPLE_INTERVAL_MS) {
    lastSample = millis();

    float temp = readTemperature();
    float ph   = readPH();

    Serial.printf("[Sensor] Temp: %.2f°C  |  pH: %.2f\n", temp, ph);

    publishFloat(TOPIC_TEMP, temp);
    publishFloat(TOPIC_PH,   ph);
    publishStatusJSON(temp, ph);
  }
}

// ── Sensor Reads ─────────────────────────────────────────────
float readTemperature() {
  tempSensor.requestTemperatures();
  float t = tempSensor.getTempCByIndex(0);
  if (t == DEVICE_DISCONNECTED_C) {
    Serial.println("[WARN] DS18B20 not found!");
    return -999.0;
  }
  return t;
}

float readPH() {
  long sum = 0;
  for (int i = 0; i < PH_SAMPLES; i++) {
    sum += analogRead(PH_ANALOG_PIN);
    delay(10);
  }
  float adcAvg  = sum / (float)PH_SAMPLES;
  float voltage = adcAvg * (3.3 / 4095.0);
  float ph      = 7.0 + ((V_AT_PH7 - voltage) / PH_SLOPE) + PH_OFFSET;
  return constrain(ph, 0.0, 14.0);
}

// ── MQTT Helpers ─────────────────────────────────────────────
void publishFloat(const char* topic, float value) {
  char buf[16];
  dtostrf(value, 1, 2, buf);
  mqtt.publish(topic, buf, false);
}

void publishStatusJSON(float temp, float ph) {
  StaticJsonDocument<128> doc;
  doc["temperature"] = serialized(String(temp, 2));
  doc["ph"]          = serialized(String(ph,   2));
  doc["uptime_s"]    = millis() / 1000;
  char buf[128];
  serializeJson(doc, buf);
  mqtt.publish(TOPIC_STATUS, buf, true);
}

// ── WiFi & MQTT Connect ──────────────────────────────────────
void connectWiFi() {
  Serial.printf("[WiFi] Connecting to %s", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.printf("\n[WiFi] Connected. IP: %s\n", WiFi.localIP().toString().c_str());
}

void connectMQTT() {
  while (!mqtt.connected()) {
    Serial.print("[MQTT] Connecting to Node-RED broker...");
    if (mqtt.connect(MQTT_CLIENT)) {
      Serial.println(" OK");
    } else {
      Serial.printf(" Failed (rc=%d). Retry in 3s\n", mqtt.state());
      delay(3000);
    }
  }
}
