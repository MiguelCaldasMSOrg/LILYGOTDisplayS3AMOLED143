#pragma once

#include <stdint.h>

// FT3168 capacitive touch controller. It has no reset GPIO, so it is never put into hibernation.
namespace touchPanel {
  struct Point {
    int x = 0;
    int y = 0;
  };

  bool begin();
  bool read(Point &point);
  // Last gesture seen by the controller: "none", "left", "right", "up", "down" or "double tap".
  const char *gesture();
  uint8_t deviceId();
}
