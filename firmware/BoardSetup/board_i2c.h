#pragma once

#include <stddef.h>
#include <stdint.h>

// The I2C bus shared by the touch controller, the RTC and the power-management chip.
namespace boardI2c {
  void begin();
  bool probe(uint8_t address);
  bool read(uint8_t address, uint8_t reg, uint8_t *data, size_t length);
  bool write(uint8_t address, uint8_t reg, const uint8_t *data, size_t length);
  bool readByte(uint8_t address, uint8_t reg, uint8_t &value);
  bool writeByte(uint8_t address, uint8_t reg, uint8_t value);
  // Replaces the bits selected by mask and keeps the rest.
  bool updateByte(uint8_t address, uint8_t reg, uint8_t mask, uint8_t value);
}
