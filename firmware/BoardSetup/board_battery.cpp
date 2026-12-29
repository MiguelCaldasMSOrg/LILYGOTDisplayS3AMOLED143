#include "board_battery.h"

#include <Arduino.h>

#include "board_config.h"

namespace battery {
  static constexpr int samples = 8;

  void begin() {
    analogReadResolution(12);
    analogSetPinAttenuation(pins::batteryVoltage, ADC_ATTENDB_MAX);
  }

  int millivolts() {
    uint32_t total = 0;
    for (int index = 0; index < samples; index++) {
      total += analogReadMilliVolts(pins::batteryVoltage);
    }
    return static_cast<int>(total * 2 / samples);
  }
}
