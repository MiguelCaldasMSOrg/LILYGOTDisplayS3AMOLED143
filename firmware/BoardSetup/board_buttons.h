#pragma once

// The BOOT button on GPIO0. The RESET button restarts the chip and cannot be read.
namespace buttons {
  enum class Event {
    none,
    shortPress,
    longPress
  };

  void begin();
  bool pressed();
  Event poll();
}
