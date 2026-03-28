#pragma once

#include <Arduino.h>

struct Ina219Measurement {
  float busVoltageV;
  float shuntVoltageMv;
  float loadVoltageV;
  float currentMa;
};

class Ina219Reader {
 public:
  Ina219Reader();

  bool begin();
  bool sample(Ina219Measurement &measurement);

 private:
  bool writeRegister(uint8_t reg, uint16_t value);
  bool readRegister(uint8_t reg, uint16_t &value);
  bool readMeasurements(Ina219Measurement &measurement);
  void printMeasurement(const Ina219Measurement &measurement);

  unsigned long lastReadAt_;
};
