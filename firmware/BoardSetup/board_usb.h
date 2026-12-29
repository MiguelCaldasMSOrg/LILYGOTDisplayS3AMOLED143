#pragma once

#include <Arduino.h>

// Native USB on GPIO19/20. Keyboard emulation needs the "USB-OTG (TinyUSB)" USB mode.
namespace boardUsb {
  void begin();
  // Starts the serial console so that a print waits at most about 40ms, not 2s, when nothing on the computer reads the port.
  void beginSerial();
  bool keyboardAvailable();
  // True while a USB host is attached.
  bool hostConnected();
  bool type(const String &text);
  const char *modeName();
}
