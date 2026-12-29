#pragma once

#include <Arduino.h>

// The Qwiic/STEMMA QT connector (second I2C bus) and the free GPIOs on headers H1 and H2.
namespace expansion {
  // Space-separated addresses of the devices that answer on the Qwiic connector.
  String scanQwiic();
  bool isHeaderPin(int pin);
  // Returns -1 for pins that are not free header pins. Configures the pin as an input.
  int readPin(int pin);
  bool writePin(int pin, bool high);
}
