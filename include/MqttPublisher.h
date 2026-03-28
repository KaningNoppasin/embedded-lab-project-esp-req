#pragma once

#include <Arduino.h>
#include <WiFiClient.h>

#include "Ina219Reader.h"

class PubSubClient;

class MqttPublisher {
 public:
  MqttPublisher(WiFiClient &wifiClient, const char *brokerHost, uint16_t brokerPort, const char *temperatureTopic,
                const char *ina219Topic);

  void begin();
  void loop(float temperature);
  void publishTemperature(float temperature);
  void publishIna219(const Ina219Measurement &measurement);

 private:
  bool ensureConnected();

  PubSubClient *mqttClient_;
  const char *brokerHost_;
  uint16_t brokerPort_;
  const char *temperatureTopic_;
  const char *ina219Topic_;
  unsigned long lastTemperaturePublishAt_;
};
