#pragma once

#include "board_touch.h"

// Connects LVGL to the display and the touch controller.
namespace lvglPort {
  // acceptTouch is called when a finger lands; returning false ignores that touch until it lifts.
  bool begin(bool (*acceptTouch)());
  void update();
  // Position of the finger, when one is down.
  bool touching(touchPanel::Point &point);
}
