#pragma once

#include <Arduino.h>

// Native USB on GPIO19/20. Keyboard emulation needs the "USB-OTG (TinyUSB)" USB mode.
namespace boardUsb {
  void begin();
  bool keyboardAvailable();
  // True while a USB host is attached.
  bool hostConnected();
  bool type(const String &text);
  const char *modeName();
}
