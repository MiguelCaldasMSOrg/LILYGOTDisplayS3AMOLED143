#pragma once

#include <Arduino.h>

// Bluetooth LE: a battery service while running, and a scan for nearby devices.
namespace bluetooth {
  bool start(const char *name);
  void stop();
  bool running();
  bool connected();
  void setBatteryLevel(uint8_t percent);
  // Scans for a few seconds in the background. Starts Bluetooth if needed.
  bool startScan(const char *name);
  bool scanning();
  // One "name signal" line per device found by the last scan.
  String scanSummary(int maximumLines);
}
