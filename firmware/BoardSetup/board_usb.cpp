#include "board_usb.h"

#include <Arduino.h>

#if !ARDUINO_USB_MODE
#error "Set the board's USB Mode to Hardware CDC and JTAG"
#endif

namespace boardUsb {
  void beginSerial() {
#if ARDUINO_USB_CDC_ON_BOOT
    // By default a print waits about 2s when the port is closed and its 256-byte buffer is full.
    Serial.setTxBufferSize(4096);
    Serial.setTxTimeoutMs(2);
#endif
    Serial.begin(115200);
  }

  bool hostConnected() {
    return HWCDC::isPlugged();
  }
}
