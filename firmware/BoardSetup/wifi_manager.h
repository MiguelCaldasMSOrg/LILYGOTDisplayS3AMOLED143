#pragma once

#include <Arduino.h>
#include <vector>

#include "wifi_logic.h"

// Station-mode Wi-Fi: scanning, verified joining and the saved network.
namespace wifiManager {
  void begin();
  // Starts a background scan. Cancels a join in progress.
  void startScan();
  bool scanning();
  // True once after a scan ends; succeeded tells whether networks() is up to date.
  bool takeScanResult(bool &succeeded);
  const std::vector<wifiLogic::Network> &networks();

  // Credentials are saved only after this network has connected, and only when save is true.
  void join(const String &ssid, const String &password, bool save);
  void cancel();
  void forget();
  bool joining();
  wifiLogic::Phase phase();
  wifiLogic::Failure failure();
  String joinSsid();
  String joinPassword();
  // True once after a join ends, successfully or not.
  bool takeJoinResult();

  bool connected();
  String connectedSsid();
  String address();
  int rssi();
  String savedSsid();
  String savedPassword();
  void update();
}
