#pragma once

#include <stdint.h>

// Battery voltage through the 100K/100K divider on GPIO4.
namespace battery {
  void begin();
  int millivolts();
}
