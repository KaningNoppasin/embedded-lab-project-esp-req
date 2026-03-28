#include "MqttPublisher.h"

#include <PubSubClient.h>
#include <WiFi.h>

namespace {

constexpr unsigned long MQTT_RETRY_DELAY_MS = 2000;
constexpr unsigned long MQTT_TEMPERATURE_PUBLISH_INTERVAL_MS = 5000;

}  // namespace

MqttPublisher::MqttPublisher(WiFiClient &wifiClient, const char *brokerHost, uint16_t brokerPort,
                             const char *temperatureTopic, const char *ina219Topic)
    : mqttClient_(new PubSubClient(wifiClient)),
      brokerHost_(brokerHost),
      brokerPort_(brokerPort),
      temperatureTopic_(temperatureTopic),
      ina219Topic_(ina219Topic),
      lastTemperaturePublishAt_(0) {}

void MqttPublisher::begin() {
  mqttClient_->setServer(brokerHost_, brokerPort_);
}

bool MqttPublisher::ensureConnected() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("MQTT skipped: WiFi not connected.");
    return false;
  }

  if (mqttClient_->connected()) {
    return true;
  }

  Serial.print("Connecting to MQTT broker ");
  Serial.print(brokerHost_);
  Serial.print(":");
  Serial.println(brokerPort_);

  while (!mqttClient_->connected()) {
    const String clientId = String("esp32-client-") + String((uint32_t)ESP.getEfuseMac(), HEX);
    if (mqttClient_->connect(clientId.c_str())) {
      Serial.println("MQTT connected.");
      return true;
    }

    Serial.print("MQTT connect failed, rc=");
    Serial.println(mqttClient_->state());
    delay(MQTT_RETRY_DELAY_MS);
  }

  return false;
}

void MqttPublisher::publishTemperature(float temperature) {
  if (!ensureConnected()) {
    return;
  }

  char payload[16];
  dtostrf(temperature, 0, 1, payload);

  if (mqttClient_->publish(temperatureTopic_, payload)) {
    Serial.print("Published to ");
    Serial.print(temperatureTopic_);
    Serial.print(": ");
    Serial.println(payload);
  } else {
    Serial.println("MQTT temperature publish failed.");
  }
}

void MqttPublisher::publishIna219(const Ina219Measurement &measurement) {
  if (!ensureConnected()) {
    return;
  }

  char payload[160];
  snprintf(payload, sizeof(payload),
           "{\"bus_voltage_v\":%.3f,\"shunt_voltage_mv\":%.3f,\"load_voltage_v\":%.3f,\"current_ma\":%.3f}",
           measurement.busVoltageV, measurement.shuntVoltageMv, measurement.loadVoltageV, measurement.currentMa);

  if (mqttClient_->publish(ina219Topic_, payload)) {
    Serial.print("Published to ");
    Serial.print(ina219Topic_);
    Serial.print(": ");
    Serial.println(payload);
  } else {
    Serial.println("MQTT INA219 publish failed.");
  }
}

void MqttPublisher::loop(float temperature) {
  if (!ensureConnected()) {
    return;
  }

  mqttClient_->loop();

  const unsigned long now = millis();
  if (lastTemperaturePublishAt_ == 0 || now - lastTemperaturePublishAt_ >= MQTT_TEMPERATURE_PUBLISH_INTERVAL_MS) {
    publishTemperature(temperature);
    lastTemperaturePublishAt_ = now;
  }
}
