#include "board_expansion.h"

#include <Wire.h>

#include "board_config.h"

namespace expansion {
  static bool qwiicReady = false;

  String scanQwiic() {
    if (!qwiicReady) {
      qwiicReady = Wire1.begin(pins::qwiicSda, pins::qwiicScl, 100000);
    }
    if (!qwiicReady) {
      return "bus error";
    }
    String found;
    for (uint8_t address = 0x08; address < 0x78; address++) {
      Wire1.beginTransmission(address);
      if (Wire1.endTransmission() == 0) {
        found += "0x" + String(address, HEX) + " ";
      }
    }
    found.trim();
    return found.length() > 0 ? found : "nothing found";
  }

  bool isHeaderPin(int pin) {
    for (int candidate: pins::header) {
      if (candidate == pin) {
        return true;
      }
    }
    return false;
  }

  int readPin(int pin) {
    if (!isHeaderPin(pin)) {
      return -1;
    }
    pinMode(pin, INPUT);
    return digitalRead(pin);
  }

  bool writePin(int pin, bool high) {
    if (!isHeaderPin(pin)) {
      return false;
    }
    pinMode(pin, OUTPUT);
    digitalWrite(pin, high ? HIGH : LOW);
    return true;
  }
}
