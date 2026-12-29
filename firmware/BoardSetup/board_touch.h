#pragma once

#include <stdint.h>

// FT3168 capacitive touch controller. It has no reset GPIO, so it is never put into hibernation.
namespace touchPanel {
  struct Point {
    // Position on the screen.
    int x = 0;
    int y = 0;
    // As reported by the controller.
    int rawX = 0;
    int rawY = 0;
  };

  bool begin();
  bool read(Point &point);
  // Gesture reporting is switched on only for the touch test page, so that taps behave the same everywhere else.
  bool setGestureMode(bool enabled);
  // Last gesture seen by the controller: "none", "left", "right", "up", "down" or "double tap".
  const char *gesture();
  uint8_t deviceId();
}
