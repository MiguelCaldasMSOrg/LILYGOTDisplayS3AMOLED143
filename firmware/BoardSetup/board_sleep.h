#pragma once

#include <stdint.h>

// Sleep and restart. BOOT wakes the board; a timer can wake it too.
namespace power {
  // Blocks until the chip wakes. The display and radios must be restored by the caller.
  void lightSleep(uint32_t seconds);
  // Does not return; waking restarts the sketch.
  void deepSleep(uint32_t seconds);
  const char *wakeReason();
}
