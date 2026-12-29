#include "board_touch.h"

#include <Arduino.h>

#include "board_config.h"
#include "board_i2c.h"

namespace touchPanel {
  static constexpr uint8_t regFingerCount = 0x02;
  static constexpr uint8_t regDeviceId = 0xa0;
  static constexpr uint8_t regGestureEnable = 0xd0;
  static constexpr uint8_t regGestureId = 0xd3;

  static uint8_t id = 0;

  bool begin() {
    if (!boardI2c::readByte(addresses::touch, regDeviceId, id)) {
      return false;
    }
    return boardI2c::writeByte(addresses::touch, regGestureEnable, 1);
  }

  bool read(Point &point) {
    uint8_t data[5];
    if (!boardI2c::read(addresses::touch, regFingerCount, data, sizeof(data))) {
      return false;
    }
    int fingers = data[0] & 0x0f;
    int x = ((data[1] & 0x0f) << 8) | data[2];
    int y = ((data[3] & 0x0f) << 8) | data[4];
    if (fingers == 0 || fingers > 2 || x >= screenSize || y >= screenSize) {
      return false;
    }
    point.x = x;
    point.y = y;
    return true;
  }

  const char *gesture() {
    uint8_t value = 0;
    if (!boardI2c::readByte(addresses::touch, regGestureId, value)) {
      return "none";
    }
    switch (value) {
      case 0x20:
        return "left";
      case 0x21:
        return "right";
      case 0x22:
        return "up";
      case 0x23:
        return "down";
      case 0x24:
        return "double tap";
      default:
        return "none";
    }
  }

  uint8_t deviceId() {
    return id;
  }
}
