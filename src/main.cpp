#include <Arduino.h>
#include <math.h>
#include <WiFiClient.h>

#include "ApiClient.h"
#include "CommandProcessor.h"
#include "Dht11Reader.h"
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
constexpr char MQTT_TEMPERATURE_TOPIC[] = "esp32/temperature";
constexpr char MQTT_INA219_TOPIC[] = "esp32/ina219";
constexpr char MQTT_TRANSACTION_STATUS_TOPIC[] = "esp32/transaction/status";
constexpr uint8_t DHT11_DATA_PIN = 18;

ApiClient apiClient(WIFI_SSID, WIFI_PASSWORD, API_BASE_URL);
CommandProcessor commandProcessor(apiClient);
WiFiClient mqttWifiClient;
MqttPublisher mqttPublisher(mqttWifiClient, MQTT_BROKER_HOST, MQTT_BROKER_PORT, MQTT_TEMPERATURE_TOPIC,
                           MQTT_INA219_TOPIC, MQTT_TRANSACTION_STATUS_TOPIC);
Dht11Reader dht11Reader(DHT11_DATA_PIN);
Ina219Reader ina219Reader;

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(1000);

  apiClient.connectToWiFi();
  mqttPublisher.begin();
  dht11Reader.begin();
  ina219Reader.begin();
  commandProcessor.printMenu();
}

void loop() {
  commandProcessor.readSerialCommands();

  static float latestTemperatureCelsius = NAN;
  float sampledTemperatureCelsius = 0.0f;
  if (dht11Reader.sample(sampledTemperatureCelsius)) {
    latestTemperatureCelsius = sampledTemperatureCelsius;
  }

  Ina219Measurement measurement = {};
  if (ina219Reader.sample(measurement)) {
    mqttPublisher.publishIna219(measurement);
  }
  mqttPublisher.loop(latestTemperatureCelsius);

  if (mqttPublisher.hasNewTransactionStatus()) {
    Serial.print("Latest transaction status outside handleMessage: ");
    Serial.println(mqttPublisher.lastTransactionStatus());
    Serial.print("Latest transaction published_at outside handleMessage: ");
    Serial.println(mqttPublisher.lastTransactionPublishedAt());
    mqttPublisher.clearNewTransactionStatus();
  }
}
