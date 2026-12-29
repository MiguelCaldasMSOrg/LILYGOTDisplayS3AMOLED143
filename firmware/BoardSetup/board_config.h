#pragma once

#include <stdint.h>

// Pin map of the LILYGO T-Display S3 AMOLED 1.43, schematic V1.0.
namespace pins {
  constexpr int boot = 0;
  constexpr int batteryVoltage = 4;
  constexpr int i2cScl = 6;
  constexpr int i2cSda = 7;
  constexpr int displayCs = 10;
  constexpr int displayD0 = 11;
  constexpr int displayClock = 12;
  constexpr int displayD1 = 13;
  constexpr int displayD2 = 14;
  constexpr int displayD3 = 15;
  constexpr int displayEnable = 16;
  constexpr int displayReset = 17;
  constexpr int sdCs = 38;
  constexpr int sdMosi = 39;
  constexpr int sdMiso = 40;
  constexpr int sdClock = 41;
  constexpr int qwiicSda = 43;
  constexpr int qwiicScl = 44;
  // Header pins with no on-board function. GPIO 3, 45 and 46 are strapping pins.
  constexpr int header[] = {1, 2, 3, 5, 18, 21, 42, 45, 46, 47, 48};
}

namespace addresses {
  constexpr uint8_t touch = 0x38;
  constexpr uint8_t rtc = 0x51;
  constexpr uint8_t pmu = 0x6a;
}

constexpr int screenSize = 466;

// Measured on one board: the touch controller reports positions about 1.19 times further from the centre than the finger.
constexpr int touchScalePercent = 119;
// Reported for a finger at the centre of the screen.
constexpr int touchRawCentreX = 238;
constexpr int touchRawCentreY = 239;
// The controller's readings stop at 1 and 465 short of the rim, so a finger anywhere further out reads the same. These are the positions used for those readings.
constexpr int touchRimLow = 18;
constexpr int touchRimHigh = 435;
