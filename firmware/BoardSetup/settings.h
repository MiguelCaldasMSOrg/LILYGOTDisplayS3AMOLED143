#pragma once

#include <Arduino.h>

// Values kept in nonvolatile storage.
namespace settings {
  bool loadCredentials(String &ssid, String &password);
  bool saveCredentials(const String &ssid, const String &password);
  void forgetCredentials();
  bool batteryFitted();
  void setBatteryFitted(bool fitted);
  uint8_t brightness();
  void setBrightness(uint8_t level);
  int utcOffsetMinutes();
  void setUtcOffsetMinutes(int minutes);
}
