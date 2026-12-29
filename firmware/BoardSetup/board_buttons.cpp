#include "board_buttons.h"

#include <Arduino.h>

#include "board_config.h"

namespace buttons {
  static constexpr uint32_t debounceMs = 30;
  static constexpr uint32_t longPressMs = 1200;

  static bool stable = false;
  static bool lastRaw = false;
  static bool longSent = false;
  static uint32_t changedAt = 0;
  static uint32_t pressedAt = 0;

  void begin() {
    pinMode(pins::boot, INPUT_PULLUP);
    // A button held during start-up is ignored until it is released.
    stable = pressed();
    lastRaw = stable;
    longSent = stable;
  }

  bool pressed() {
    return digitalRead(pins::boot) == LOW;
  }

  Event poll() {
    bool raw = pressed();
    uint32_t now = millis();
    if (raw != lastRaw) {
      lastRaw = raw;
      changedAt = now;
    }
    if (raw != stable && now - changedAt >= debounceMs) {
      stable = raw;
      if (stable) {
        pressedAt = now;
        longSent = false;
      } else if (!longSent) {
        return Event::shortPress;
      }
    }
    if (stable && !longSent && now - pressedAt >= longPressMs) {
      longSent = true;
      return Event::longPress;
    }
    return Event::none;
  }
}
