#pragma once

// Native USB on GPIO19/20: the serial console and flashing.
namespace boardUsb {
  // Starts the serial console so that a print waits at most about 40ms, not 2s, when nothing on the computer reads the port.
  void beginSerial();
  // True while a USB host is attached.
  bool hostConnected();
}
