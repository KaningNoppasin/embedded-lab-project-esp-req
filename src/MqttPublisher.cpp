#include "MqttPublisher.h"

#include <math.h>
#include <PubSubClient.h>
#include <WiFi.h>

namespace {

constexpr unsigned long MQTT_RETRY_DELAY_MS = 2000;
constexpr unsigned long MQTT_TEMPERATURE_PUBLISH_INTERVAL_MS = 5000;
MqttPublisher *g_mqttPublisher = nullptr;

void mqttMessageCallback(char *topic, uint8_t *payload, unsigned int length) {
  if (g_mqttPublisher != nullptr) {
    g_mqttPublisher->handleMessage(topic, payload, length);
  }
}

}  // namespace

MqttPublisher::MqttPublisher(WiFiClient &wifiClient, const char *brokerHost, uint16_t brokerPort,
                             const char *temperatureTopic, const char *ina219Topic,
                             const char *transactionStatusTopic)
    : mqttClient_(new PubSubClient(wifiClient)),
      brokerHost_(brokerHost),
      brokerPort_(brokerPort),
      temperatureTopic_(temperatureTopic),
      ina219Topic_(ina219Topic),
      transactionStatusTopic_(transactionStatusTopic),
      lastTemperaturePublishAt_(0),
      hasNewTransactionStatus_(false) {}

void MqttPublisher::begin() {
  g_mqttPublisher = this;
  mqttClient_->setServer(brokerHost_, brokerPort_);
  mqttClient_->setCallback(mqttMessageCallback);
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
      subscribeTopics();
      return true;
    }

    Serial.print("MQTT connect failed, rc=");
    Serial.println(mqttClient_->state());
    delay(MQTT_RETRY_DELAY_MS);
  }

  return false;
}

void MqttPublisher::subscribeTopics() {
  if (mqttClient_->subscribe(transactionStatusTopic_)) {
    Serial.print("Subscribed to ");
    Serial.println(transactionStatusTopic_);
  } else {
    Serial.print("MQTT subscribe failed for ");
    Serial.println(transactionStatusTopic_);
  }
}

String MqttPublisher::extractJsonString(const String &payload, const char *key) {
  const String pattern = String("\"") + key + "\":";
  const int keyPos = payload.indexOf(pattern);
  if (keyPos < 0) {
    return "";
  }

  int valueStart = payload.indexOf('"', keyPos + pattern.length());
  if (valueStart < 0) {
    return "";
  }
  valueStart++;

  const int valueEnd = payload.indexOf('"', valueStart);
  if (valueEnd < 0) {
    return "";
  }

  return payload.substring(valueStart, valueEnd);
}

void MqttPublisher::handleMessage(char *topic, uint8_t *payload, unsigned int length) {
  String message;
  message.reserve(length);
  for (unsigned int i = 0; i < length; ++i) {
    message += static_cast<char>(payload[i]);
  }

  Serial.print("MQTT message on ");
  Serial.print(topic);
  Serial.print(": ");
  Serial.println(message);

  if (String(topic) != transactionStatusTopic_) {
    return;
  }

  const String status = extractJsonString(message, "status");
  const String publishedAt = extractJsonString(message, "published_at");

  lastTransactionStatus_ = status;
  lastTransactionPublishedAt_ = publishedAt;
  hasNewTransactionStatus_ = true;

  Serial.print("Transaction status: ");
  Serial.println(status.length() > 0 ? status : "unknown");
  Serial.print("Published at: ");
  Serial.println(publishedAt.length() > 0 ? publishedAt : "unknown");
  Serial.println();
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

  if (isnan(temperature)) {
    return;
  }

  const unsigned long now = millis();
  if (lastTemperaturePublishAt_ == 0 || now - lastTemperaturePublishAt_ >= MQTT_TEMPERATURE_PUBLISH_INTERVAL_MS) {
    publishTemperature(temperature);
    lastTemperaturePublishAt_ = now;
  }
}

const String &MqttPublisher::lastTransactionStatus() const {
  return lastTransactionStatus_;
}

const String &MqttPublisher::lastTransactionPublishedAt() const {
  return lastTransactionPublishedAt_;
}

bool MqttPublisher::hasNewTransactionStatus() const {
  return hasNewTransactionStatus_;
}

void MqttPublisher::clearNewTransactionStatus() {
  hasNewTransactionStatus_ = false;
}
