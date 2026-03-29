#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClient.h>

#include "Ina219Reader.h"
#include "MqttPublisher.h"

namespace {

constexpr char WIFI_SSID[] = "your-wifi";
constexpr char WIFI_PASSWORD[] = "your-password";
constexpr char MQTT_BROKER_HOST[] = "192.168.1.105";
constexpr uint16_t MQTT_BROKER_PORT = 1883;
constexpr char MQTT_TEMPERATURE_TOPIC[] = "esp32/temperature";
constexpr char MQTT_INA219_TOPIC[] = "esp32/ina219";
constexpr char MQTT_TRANSACTION_STATUS_TOPIC[] = "esp32/transaction/status";
constexpr float MOCK_TEMPERATURE = 25.2f;
constexpr unsigned long WIFI_RETRY_DELAY_MS = 500;

WiFiClient mqttWifiClient;
MqttPublisher mqttPublisher(mqttWifiClient, MQTT_BROKER_HOST, MQTT_BROKER_PORT, MQTT_TEMPERATURE_TOPIC,
                           MQTT_INA219_TOPIC, MQTT_TRANSACTION_STATUS_TOPIC);
Ina219Reader ina219Reader;

void connectToWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(WIFI_RETRY_DELAY_MS);
    Serial.print(".");
  }

  Serial.println();
  Serial.print("Connected. IP: ");
  Serial.println(WiFi.localIP());
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(1000);

  connectToWiFi();
  mqttPublisher.begin();
  ina219Reader.begin();
}

void loop() {
  Ina219Measurement measurement = {};
  if (ina219Reader.sample(measurement)) {
    mqttPublisher.publishIna219(measurement);
  }

  mqttPublisher.loop(MOCK_TEMPERATURE);

  if (mqttPublisher.hasNewTransactionStatus()) {
    Serial.print("Latest transaction status: ");
    Serial.println(mqttPublisher.lastTransactionStatus());
    Serial.print("Latest transaction published_at: ");
    Serial.println(mqttPublisher.lastTransactionPublishedAt());
    mqttPublisher.clearNewTransactionStatus();
  }
}
