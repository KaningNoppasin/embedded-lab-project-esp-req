#pragma once

#include <Arduino.h>
#include <WiFiClient.h>

#include "Ina219Reader.h"

class PubSubClient;

class MqttPublisher {
 public:
  MqttPublisher(WiFiClient &wifiClient, const char *brokerHost, uint16_t brokerPort, const char *temperatureTopic,
                const char *ina219Topic, const char *transactionStatusTopic);

  void begin();
  void loop(float temperature);
  void publishTemperature(float temperature);
  void publishIna219(const Ina219Measurement &measurement);
  void handleMessage(char *topic, uint8_t *payload, unsigned int length);
  const String &lastTransactionStatus() const;
  const String &lastTransactionPublishedAt() const;
  bool hasNewTransactionStatus() const;
  void clearNewTransactionStatus();

 private:
  bool ensureConnected();
  void subscribeTopics();
  String extractJsonString(const String &payload, const char *key);

  PubSubClient *mqttClient_;
  const char *brokerHost_;
  uint16_t brokerPort_;
  const char *temperatureTopic_;
  const char *ina219Topic_;
  const char *transactionStatusTopic_;
  unsigned long lastTemperaturePublishAt_;
  String lastTransactionStatus_;
  String lastTransactionPublishedAt_;
  bool hasNewTransactionStatus_;
};
