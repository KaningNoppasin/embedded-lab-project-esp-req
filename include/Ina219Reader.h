#pragma once

#include <Arduino.h>

class Ina219Reader {
 public:
  Ina219Reader();

  bool begin();
  void loop();

 private:
  bool writeRegister(uint8_t reg, uint16_t value);
  bool readRegister(uint8_t reg, uint16_t &value);
  bool readMeasurements(float &busVoltageV, float &shuntVoltageMv, float &loadVoltageV, float &currentMa);

  unsigned long lastReadAt_;
};
