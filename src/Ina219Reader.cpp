#include "Ina219Reader.h"

#include <Wire.h>

namespace {

constexpr unsigned long INA219_READ_INTERVAL_MS = 2000;
constexpr uint8_t INA219_ADDRESS = 0x40;
constexpr uint8_t INA219_REG_CONFIG = 0x00;
constexpr uint8_t INA219_REG_SHUNT_VOLTAGE = 0x01;
constexpr uint8_t INA219_REG_BUS_VOLTAGE = 0x02;
constexpr uint8_t INA219_REG_CURRENT = 0x04;
constexpr uint8_t INA219_REG_CALIBRATION = 0x05;

// 32V range, gain /8 (320mV), 12-bit bus ADC, 12-bit shunt ADC, continuous shunt+bus.
constexpr uint16_t INA219_CONFIG_32V_2A = 0x399F;
// Calibration for 100uA current LSB, matching the common 32V/2A setup.
constexpr uint16_t INA219_CALIBRATION_32V_2A = 4096;

}  // namespace

Ina219Reader::Ina219Reader() : lastReadAt_(0) {}

bool Ina219Reader::begin() {
  Wire.begin();

  if (!writeRegister(INA219_REG_CALIBRATION, INA219_CALIBRATION_32V_2A) ||
      !writeRegister(INA219_REG_CONFIG, INA219_CONFIG_32V_2A)) {
    Serial.println("INA219 not found.");
    return false;
  }

  Serial.println("INA219 initialized.");
  return true;
}

bool Ina219Reader::writeRegister(uint8_t reg, uint16_t value) {
  Wire.beginTransmission(INA219_ADDRESS);
  Wire.write(reg);
  Wire.write(static_cast<uint8_t>(value >> 8));
  Wire.write(static_cast<uint8_t>(value & 0xFF));
  return Wire.endTransmission() == 0;
}

bool Ina219Reader::readRegister(uint8_t reg, uint16_t &value) {
  Wire.beginTransmission(INA219_ADDRESS);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) {
    return false;
  }

  const uint8_t bytesRead = Wire.requestFrom(INA219_ADDRESS, static_cast<uint8_t>(2));
  if (bytesRead != 2) {
    return false;
  }

  value = static_cast<uint16_t>(Wire.read()) << 8;
  value |= static_cast<uint16_t>(Wire.read());
  return true;
}

bool Ina219Reader::readMeasurements(float &busVoltageV, float &shuntVoltageMv, float &loadVoltageV,
                                    float &currentMa) {
  uint16_t rawShuntVoltage = 0;
  uint16_t rawBusVoltage = 0;
  uint16_t rawCurrent = 0;

  if (!writeRegister(INA219_REG_CALIBRATION, INA219_CALIBRATION_32V_2A) ||
      !readRegister(INA219_REG_SHUNT_VOLTAGE, rawShuntVoltage) ||
      !readRegister(INA219_REG_BUS_VOLTAGE, rawBusVoltage) ||
      !readRegister(INA219_REG_CURRENT, rawCurrent)) {
    return false;
  }

  const int16_t signedShuntVoltage = static_cast<int16_t>(rawShuntVoltage);
  const int16_t signedCurrent = static_cast<int16_t>(rawCurrent);

  shuntVoltageMv = signedShuntVoltage * 0.01f;
  busVoltageV = static_cast<float>((rawBusVoltage >> 3) * 4) / 1000.0f;
  currentMa = signedCurrent * 0.1f;
  loadVoltageV = busVoltageV + (shuntVoltageMv / 1000.0f);
  return true;
}

void Ina219Reader::loop() {
  const unsigned long now = millis();
  if (lastReadAt_ != 0 && now - lastReadAt_ < INA219_READ_INTERVAL_MS) {
    return;
  }

  lastReadAt_ = now;

  float shuntVoltageMv = 0.0f;
  float busVoltageV = 0.0f;
  float currentMa = 0.0f;
  float loadVoltageV = 0.0f;

  if (!readMeasurements(busVoltageV, shuntVoltageMv, loadVoltageV, currentMa)) {
    Serial.println("INA219 read failed.");
    Serial.println();
    return;
  }

  Serial.print("INA219 Bus Voltage: ");
  Serial.print(busVoltageV);
  Serial.println(" V");

  Serial.print("INA219 Shunt Voltage: ");
  Serial.print(shuntVoltageMv);
  Serial.println(" mV");

  Serial.print("INA219 Load Voltage: ");
  Serial.print(loadVoltageV);
  Serial.println(" V");

  Serial.print("INA219 Current: ");
  Serial.print(currentMa);
  Serial.println(" mA");
  Serial.println();
}
