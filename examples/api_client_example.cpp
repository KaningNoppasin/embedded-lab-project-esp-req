#include <Arduino.h>

#include "ApiClient.h"

namespace {

constexpr char WIFI_SSID[] = "your-wifi";
constexpr char WIFI_PASSWORD[] = "your-password";
constexpr char API_BASE_URL[] = "http://192.168.1.105:8080";

ApiClient apiClient(WIFI_SSID, WIFI_PASSWORD, API_BASE_URL);

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(1000);

  apiClient.connectToWiFi();

  apiClient.createUser("new-rfid");
  apiClient.getAllUsers();
  apiClient.getUserAmountByRfid("new-rfid");
  apiClient.updateUserAmountByRfid("new-rfid", 100);
  apiClient.deleteUserByRfid("new-rfid");

  apiClient.createTransaction("b46c357d-0aff-4163-a793-32510bbdfa91", "C");
  apiClient.getAllTransactions();
  apiClient.getTransactionsByUserRfidHashed(
      "e8eb2684fcf9b65f510429341f52866bf53d45770a6b8a3756925e9f9073e533");
}

void loop() {}
