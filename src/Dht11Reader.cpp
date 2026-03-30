#include "Dht11Reader.h"

#include <DHT.h>
#include <math.h>

namespace {

constexpr uint8_t DHT11_TYPE = DHT11;
constexpr unsigned long DHT11_READ_INTERVAL_MS = 2000;

}  // namespace

Dht11Reader::Dht11Reader(uint8_t dataPin) : sensor_(new DHT(dataPin, DHT11_TYPE)), lastReadAt_(0) {}

Dht11Reader::~Dht11Reader() {
  delete sensor_;
}

void Dht11Reader::begin() {
  sensor_->begin();
  Serial.println("DHT11 initialized.");
}

bool Dht11Reader::sample(float &temperatureCelsius) {
  const unsigned long now = millis();
  if (lastReadAt_ != 0 && now - lastReadAt_ < DHT11_READ_INTERVAL_MS) {
    return false;
  }

  lastReadAt_ = now;

  const float measuredTemperature = sensor_->readTemperature();
  if (isnan(measuredTemperature)) {
    Serial.println("DHT11 read failed.");
    return false;
  }

  temperatureCelsius = measuredTemperature;
  Serial.print("DHT11 Temperature: ");
  Serial.print(temperatureCelsius);
  Serial.println(" C");
  return true;
}
