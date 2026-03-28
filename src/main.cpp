#include <Arduino.h>
#include <WiFiClient.h>

#include "ApiClient.h"
#include "CommandProcessor.h"
#include "Ina219Reader.h"
#include "MqttPublisher.h"

namespace {

constexpr char WIFI_SSID[] = "labfundamental_2.4GHz";
constexpr char WIFI_PASSWORD[] = "labfund1234";
// constexpr char API_BASE_URL[] = "http://192.168.1.10:8080";
constexpr char API_BASE_URL[] = "http://192.168.1.105:8080";

// constexpr char MQTT_BROKER_HOST[] = "broker.hivemq.com";
constexpr char MQTT_BROKER_HOST[] = "192.168.1.105";
constexpr uint16_t MQTT_BROKER_PORT = 1883;
constexpr char MQTT_TOPIC[] = "esp32/temperature";
constexpr float STATIC_TEMPERATURE = 25.2f;

ApiClient apiClient(WIFI_SSID, WIFI_PASSWORD, API_BASE_URL);
CommandProcessor commandProcessor(apiClient);
WiFiClient mqttWifiClient;
MqttPublisher mqttPublisher(mqttWifiClient, MQTT_BROKER_HOST, MQTT_BROKER_PORT, MQTT_TOPIC);
Ina219Reader ina219Reader;

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(1000);

  apiClient.connectToWiFi();
  mqttPublisher.begin();
  ina219Reader.begin();
  commandProcessor.printMenu();
}

void loop() {
  commandProcessor.readSerialCommands();
  ina219Reader.loop();
  mqttPublisher.loop(STATIC_TEMPERATURE);
}
