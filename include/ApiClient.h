#pragma once

#include <Arduino.h>

class ApiClient {
 public:
  ApiClient(const char *wifiSsid, const char *wifiPassword, const char *apiBaseUrl);

  void connectToWiFi();
  void createUser(const String &rfid);
  void getAllUsers();
  void getUserAmountByRfid(const String &rfid);
  void updateUserAmountByRfid(const String &rfid, int amount);
  void deleteUserByRfid(const String &rfid);
  void createTransaction(const String &rfid, const String &type);
  void getAllTransactions();
  void getTransactionsByUserRfidHashed(const String &rfidHashed);
  void getTransactionTypes();

 private:
  void ensureWiFi();
  void performRequest(const char *method, const String &path, const String &body = "");

  const char *wifiSsid_;
  const char *wifiPassword_;
  const char *apiBaseUrl_;
};
