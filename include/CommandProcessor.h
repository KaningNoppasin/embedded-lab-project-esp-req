#pragma once

#include <Arduino.h>

class ApiClient;

class CommandProcessor {
 public:
  explicit CommandProcessor(ApiClient &apiClient);

  void printMenu() const;
  void readSerialCommands();

 private:
  bool hasRequiredArgs(int count, int required, const __FlashStringHelper *usage) const;
  int splitArgs(String input, String args[], int maxArgs) const;
  void runCommand(const String &commandLine);

  ApiClient &apiClient_;
  String serialBuffer_;
};
