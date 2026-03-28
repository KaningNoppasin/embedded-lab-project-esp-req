#include <Arduino.h>

#include "ApiClient.h"
#include "CommandProcessor.h"

namespace {

constexpr char WIFI_SSID[] = "YOUR_WIFI_SSID";
constexpr char WIFI_PASSWORD[] = "YOUR_WIFI_PASSWORD";
constexpr char API_BASE_URL[] = "http://192.168.1.10:8080";

ApiClient apiClient(WIFI_SSID, WIFI_PASSWORD, API_BASE_URL);
CommandProcessor commandProcessor(apiClient);

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(1000);

  apiClient.connectToWiFi();
  commandProcessor.printMenu();
}

void loop() {
  commandProcessor.readSerialCommands();
}
