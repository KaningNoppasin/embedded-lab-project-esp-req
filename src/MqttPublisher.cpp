#include "MqttPublisher.h"

#include <PubSubClient.h>
#include <WiFi.h>

namespace {

constexpr unsigned long MQTT_RETRY_DELAY_MS = 2000;
constexpr unsigned long MQTT_PUBLISH_INTERVAL_MS = 5000;

}  // namespace

MqttPublisher::MqttPublisher(WiFiClient &wifiClient, const char *brokerHost, uint16_t brokerPort,
                             const char *topic)
    : mqttClient_(new PubSubClient(wifiClient)),
      brokerHost_(brokerHost),
      brokerPort_(brokerPort),
      topic_(topic),
      lastPublishAt_(0) {}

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

  if (mqttClient_->publish(topic_, payload)) {
    Serial.print("Published to ");
    Serial.print(topic_);
    Serial.print(": ");
    Serial.println(payload);
  } else {
    Serial.println("MQTT publish failed.");
  }
}

void MqttPublisher::loop(float temperature) {
  if (!ensureConnected()) {
    return;
  }

  mqttClient_->loop();

  const unsigned long now = millis();
  if (lastPublishAt_ == 0 || now - lastPublishAt_ >= MQTT_PUBLISH_INTERVAL_MS) {
    publishTemperature(temperature);
    lastPublishAt_ = now;
  }
}
