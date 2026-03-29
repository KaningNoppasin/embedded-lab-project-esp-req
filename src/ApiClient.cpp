#include "ApiClient.h"

#include <HTTPClient.h>
#include <WiFi.h>

namespace {

constexpr unsigned long WIFI_RETRY_DELAY_MS = 500;

}  // namespace

ApiClient::ApiClient(const char *wifiSsid, const char *wifiPassword, const char *apiBaseUrl)
    : wifiSsid_(wifiSsid), wifiPassword_(wifiPassword), apiBaseUrl_(apiBaseUrl) {}

void ApiClient::connectToWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(wifiSsid_, wifiPassword_);

  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(WIFI_RETRY_DELAY_MS);
    Serial.print(".");
  }

  Serial.println();
  Serial.print("Connected. IP: ");
  Serial.println(WiFi.localIP());
}

void ApiClient::ensureWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  Serial.println("WiFi disconnected. Reconnecting...");
  connectToWiFi();
}

void ApiClient::performRequest(const char *method, const String &path, const String &body) {
  ensureWiFi();
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Request aborted: no WiFi connection.");
    return;
  }

  HTTPClient http;
  const String url = String(apiBaseUrl_) + path;

  Serial.print(method);
  Serial.print(" ");
  Serial.println(url);

  http.begin(url);
  if (body.length() > 0) {
    http.addHeader("Content-Type", "application/json");
    Serial.print("Payload: ");
    Serial.println(body);
  }

  int httpCode = -1;
  if (strcmp(method, "GET") == 0) {
    httpCode = http.GET();
  } else if (strcmp(method, "POST") == 0) {
    httpCode = http.POST(body);
  } else if (strcmp(method, "PATCH") == 0) {
    httpCode = http.sendRequest("PATCH", body);
  } else if (strcmp(method, "DELETE") == 0) {
    httpCode = http.sendRequest("DELETE");
  } else {
    Serial.println("Unsupported HTTP method.");
    http.end();
    return;
  }

  Serial.print("HTTP status: ");
  Serial.println(httpCode);
  if (httpCode > 0) {
    Serial.println("Response:");
    Serial.println(http.getString());
  } else {
    Serial.print("Request failed: ");
    Serial.println(http.errorToString(httpCode));
  }

  http.end();
  Serial.println();
}

void ApiClient::createUser(const String &rfid) {
  const String body = String("{\"rfid\":\"") + rfid + "\"}";
  performRequest("POST", "/users", body);
}

void ApiClient::getAllUsers() {
  performRequest("GET", "/users");
}

void ApiClient::getUserAmountByRfid(const String &rfid) {
  performRequest("GET", String("/users/") + rfid + "/amount");
}

void ApiClient::updateUserAmountByRfid(const String &rfid, int amount) {
  const String body = String("{\"amount\":") + amount + "}";
  performRequest("PATCH", String("/users/") + rfid + "/amount", body);
}

void ApiClient::deleteUserByRfid(const String &rfid) {
  performRequest("DELETE", String("/users/") + rfid);
}

void ApiClient::createTransaction(const String &rfid, const String &type) {
  const String body = String("{\"rfid\":\"") + rfid + "\",\"type\":\"" + type + "\"}";
  performRequest("POST", "/transactions", body);
}

void ApiClient::getAllTransactions() {
  performRequest("GET", "/transactions");
}

void ApiClient::getTransactionsByUserRfidHashed(const String &rfidHashed) {
  performRequest("GET", String("/transactions/user-rfid-hashed/") + rfidHashed);
}

void ApiClient::getTransactionTypes() {
  performRequest("GET", "/transactions/types");
}
