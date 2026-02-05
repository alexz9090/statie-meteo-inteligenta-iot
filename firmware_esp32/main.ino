/*
  Statie meteo inteligenta - ESP32 + MQTT
  - Citeste DHT22 (temperatura, umiditate) si BMP280 (presiune)
  - Publica telemetry pe MQTT in format JSON
  - Foloseste topic-uri "bune": prefix iot/<proiect>/<device_id>/
  - Include LWT (Last Will) si mesaj de status online/offline
  - Compatibil Wokwi (ESP32 + DHT22 + BMP280)

  Biblioteci:
    - WiFi (built-in)
    - PubSubClient (MQTT)
    - DHT sensor library
    - Adafruit BMP280 library
*/

#include <WiFi.h>
#include <PubSubClient.h>
#include "DHTesp.h"
#include <Adafruit_BMP280.h>

///////////////////// CONFIG /////////////////////
const char* WIFI_SSID     = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";

// Public broker pentru laborator/demo.
// Daca profesorul cere HiveMQ Cloud, inlocuieste cu host/port/username/password.
const char* MQTT_HOST = "broker.hivemq.com";
const int   MQTT_PORT = 1883;

const char* PROJECT = "statie-meteo-inteligenta";
const char* DEVICE_ID = "esp32-01";

// Interval publicare
const unsigned long PUBLISH_EVERY_MS = 5000;

// Pin DHT22 (Wokwi default)
const int DHT_PIN = 15;

//////////////////////////////////////////////////

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
DHTesp dht;
Adafruit_BMP280 bmp; // I2C

unsigned long lastPublish = 0;

String topicBase() {
  // iot/<project>/<device_id>/
  String t = "iot/";
  t += PROJECT;
  t += "/";
  t += DEVICE_ID;
  t += "/";
  return t;
}

String topicTelemetry() { return topicBase() + "telemetry"; }
String topicStatus()    { return topicBase() + "status"; }
String topicCmd()       { return topicBase() + "cmd"; }     // comenzi (optional)
String topicCfg()       { return topicBase() + "cfg"; }     // configurari (optional)

void setupWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(250);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("WiFi OK, IP: ");
  Serial.println(WiFi.localIP());
}

void onMessage(char* topic, byte* payload, unsigned int length) {
  // Comenzi simple, ex: {"publish_ms":10000}
  String msg;
  msg.reserve(length + 1);
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];

  Serial.print("MQTT <- ");
  Serial.print(topic);
  Serial.print(" : ");
  Serial.println(msg);

  // Exemplu minimal: nu schimbam configurari dinamice aici ca sa ramana simplu pentru proiect.
}

void setupMqtt() {
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMessage);
}

bool mqttConnect() {
  // Last Will: daca device-ul cade, brokerul publica "offline"
  String willTopic = topicStatus();
  const char* willMsg = "offline";

  // Client ID unic
  String clientId = String(PROJECT) + "-" + DEVICE_ID + "-" + String((uint32_t)ESP.getEfuseMac(), HEX);

  Serial.print("Connecting MQTT to ");
  Serial.print(MQTT_HOST);
  Serial.print(":");
  Serial.println(MQTT_PORT);

  // connect(clientId, willTopic, willQoS, willRetain, willMessage)
  bool ok = mqtt.connect(clientId.c_str(), willTopic.c_str(), 1, true, willMsg);

  if (!ok) {
    Serial.print("MQTT connect failed, rc=");
    Serial.println(mqtt.state());
    return false;
  }

  // Status online, retained
  mqtt.publish(topicStatus().c_str(), "online", true);

  // Subscribe comenzi (optional)
  mqtt.subscribe(topicCmd().c_str(), 1);
  mqtt.subscribe(topicCfg().c_str(), 1);

  Serial.println("MQTT OK");
  return true;
}

void setupSensors() {
  dht.setup(DHT_PIN, DHTesp::DHT22);

  // BMP280 I2C default address 0x76 (Wokwi)
  if (!bmp.begin(0x76)) {
    Serial.println("BMP280 not found! Verifica wiring/diagram.json.");
  } else {
    Serial.println("BMP280 OK");
  }
}

void publishTelemetry() {
  TempAndHumidity th = dht.getTempAndHumidity();
  float pressure_hPa = NAN;
  float altitude_m = NAN;

  if (bmp.sensorID() != 0) {
    pressure_hPa = bmp.readPressure() / 100.0f; // Pa -> hPa
    altitude_m = bmp.readAltitude(1013.25);     // aproximativ, standard sea-level
  }

  // Timestamp (uptime ms) + date
  unsigned long ts = millis();

  // JSON compact
  // Exemplu:
  // {"device_id":"esp32-01","ts_ms":12345,"temp_c":24.7,"hum_pct":45.2,"press_hpa":1012.8}
  String payload = "{";
  payload += "\"device_id\":\""; payload += DEVICE_ID; payload += "\",";
  payload += "\"ts_ms\":"; payload += ts; payload += ",";
  payload += "\"temp_c\":"; payload += String(th.temperature, 2); payload += ",";
  payload += "\"hum_pct\":"; payload += String(th.humidity, 2);

  if (!isnan(pressure_hPa)) {
    payload += ",\"press_hpa\":"; payload += String(pressure_hPa, 2);
  }
  if (!isnan(altitude_m)) {
    payload += ",\"alt_m\":"; payload += String(altitude_m, 1);
  }
  payload += "}";

  mqtt.publish(topicTelemetry().c_str(), payload.c_str(), false);

  Serial.print("MQTT -> ");
  Serial.print(topicTelemetry());
  Serial.print(" : ");
  Serial.println(payload);
}

void setup() {
  Serial.begin(115200);
  delay(200);

  setupWifi();
  setupSensors();
  setupMqtt();
}

void loop() {
  if (!mqtt.connected()) {
    if (!mqttConnect()) {
      delay(1000);
      return;
    }
  }
  mqtt.loop();

  unsigned long now = millis();
  if (now - lastPublish >= PUBLISH_EVERY_MS) {
    lastPublish = now;
    publishTelemetry();
  }
}
