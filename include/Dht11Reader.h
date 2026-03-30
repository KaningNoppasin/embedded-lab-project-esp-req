#pragma once

#include <Arduino.h>

class DHT;

class Dht11Reader {
 public:
  explicit Dht11Reader(uint8_t dataPin);
  ~Dht11Reader();

  void begin();
  bool sample(float &temperatureCelsius);

 private:
  DHT *sensor_;
  unsigned long lastReadAt_;
};
