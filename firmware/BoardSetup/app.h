#pragma once

#include <Arduino.h>

// Ties the screens to the devices. The serial console uses the same operations.
namespace app {
  void begin();
  void update();
  void scanNetworks();
  void joinNetwork(const String &ssid, const String &password);
  void forgetNetwork();
  void syncClock();
  void setBatteryFitted(bool fitted);
  void setBrightness(uint8_t level);
  void lightSleep(uint32_t seconds);
  void deepSleep(uint32_t seconds);
}
