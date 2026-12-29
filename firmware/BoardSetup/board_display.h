#pragma once

#include <stdint.h>

// The 466x466 round AMOLED, an SH8601 on QSPI.
namespace boardDisplay {
  bool begin();
  void draw(int x, int y, int width, int height, uint16_t *pixels);
  void setBrightness(uint8_t level);
  void setPower(bool on);
  bool isOn();
}
