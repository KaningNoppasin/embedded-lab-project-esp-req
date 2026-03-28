#pragma once

#include <Arduino.h>
#include <WiFiClient.h>

class PubSubClient;

class MqttPublisher {
 public:
  MqttPublisher(WiFiClient &wifiClient, const char *brokerHost, uint16_t brokerPort, const char *topic);

  void begin();
  void loop(float temperature);
  void publishTemperature(float temperature);

 private:
  bool ensureConnected();

  PubSubClient *mqttClient_;
  const char *brokerHost_;
  uint16_t brokerPort_;
  const char *topic_;
  unsigned long lastPublishAt_;
};
