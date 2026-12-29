#include "board_usb.h"

#if !ARDUINO_USB_MODE
#include <USB.h>
#include <USBHIDKeyboard.h>
#endif

namespace boardUsb {
#if !ARDUINO_USB_MODE
  // Constructed before the USB stack starts so that the HID interface is part of the device.
  static USBHIDKeyboard keyboard;
#endif

  void begin() {
#if !ARDUINO_USB_MODE
    keyboard.begin();
    USB.begin();
#endif
  }

  void beginSerial() {
#if ARDUINO_USB_MODE && ARDUINO_USB_CDC_ON_BOOT
    // By default a print waits about 2s when the port is closed and its 256-byte buffer is full.
    Serial.setTxBufferSize(4096);
    Serial.setTxTimeoutMs(2);
#endif
    Serial.begin(115200);
  }

  bool keyboardAvailable() {
    return !ARDUINO_USB_MODE;
  }

  bool hostConnected() {
#if ARDUINO_USB_MODE
    return HWCDC::isPlugged();
#else
    return static_cast<bool>(USB);
#endif
  }

  bool type(const String &text) {
#if !ARDUINO_USB_MODE
    if (!hostConnected()) {
      return false;
    }
    return keyboard.print(text) == text.length();
#else
    return false;
#endif
  }

  const char *modeName() {
    return ARDUINO_USB_MODE ? "Serial/JTAG" : "USB-OTG";
  }
}
