#pragma once

#include <stdint.h>

// The 466x466 round AMOLED on QSPI. Define DISPLAY_CO5300 as 1 for panels with a CO5300 controller.
#ifndef DISPLAY_CO5300
#define DISPLAY_CO5300 0
#endif

namespace boardDisplay {
  bool begin();
  void draw(int x, int y, int width, int height, uint16_t *pixels);
  void setBrightness(uint8_t level);
  void setPower(bool on);
  bool isOn();
  const char *controllerName();
}
