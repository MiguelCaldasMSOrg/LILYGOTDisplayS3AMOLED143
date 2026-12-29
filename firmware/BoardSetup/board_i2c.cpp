#include "board_i2c.h"

#include <Arduino.h>
#include <Wire.h>

#include "board_config.h"

namespace boardI2c {
  void begin() {
    Wire.begin(pins::i2cSda, pins::i2cScl, 400000);
  }

  bool probe(uint8_t address) {
    Wire.beginTransmission(address);
    return Wire.endTransmission() == 0;
  }

  bool read(uint8_t address, uint8_t reg, uint8_t *data, size_t length) {
    Wire.beginTransmission(address);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0 || Wire.requestFrom(address, length) != length) {
      return false;
    }
    for (size_t index = 0; index < length; index++) {
      data[index] = Wire.read();
    }
    return true;
  }

  bool write(uint8_t address, uint8_t reg, const uint8_t *data, size_t length) {
    Wire.beginTransmission(address);
    Wire.write(reg);
    Wire.write(data, length);
    return Wire.endTransmission() == 0;
  }

  bool readByte(uint8_t address, uint8_t reg, uint8_t &value) {
    return read(address, reg, &value, 1);
  }

  bool writeByte(uint8_t address, uint8_t reg, uint8_t value) {
    return write(address, reg, &value, 1);
  }

  bool updateByte(uint8_t address, uint8_t reg, uint8_t mask, uint8_t value) {
    uint8_t current = 0;
    if (!readByte(address, reg, current)) {
      return false;
    }
    uint8_t next = (current & ~mask) | (value & mask);
    return next == current || writeByte(address, reg, next);
  }
}
