#include "board_rtc.h"

#include "board_config.h"
#include "board_i2c.h"

namespace rtcClock {
  static constexpr uint8_t regControl1 = 0x00;
  static constexpr uint8_t regControl2 = 0x01;
  static constexpr uint8_t regSeconds = 0x02;
  static constexpr uint8_t regAlarm = 0x09;
  static constexpr uint8_t regClockOut = 0x0d;
  static constexpr uint8_t regTimerControl = 0x0e;
  static constexpr uint8_t regTimer = 0x0f;
  static constexpr uint8_t flagAlarm = 0x08;
  static constexpr uint8_t flagTimer = 0x04;
  static constexpr uint8_t enableAlarm = 0x02;
  static constexpr uint8_t enableTimer = 0x01;

  // AF and TF are cleared by writing 0 and left unchanged by writing 1.
  static bool writeControl2(uint8_t enables, uint8_t clearFlags) {
    uint8_t value = enables | ((flagAlarm | flagTimer) & ~clearFlags);
    return boardI2c::writeByte(addresses::rtc, regControl2, value);
  }

  static bool readEnables(uint8_t &enables, uint8_t &flags) {
    uint8_t value = 0;
    if (!boardI2c::readByte(addresses::rtc, regControl2, value)) {
      return false;
    }
    enables = value & (enableAlarm | enableTimer);
    flags = value & (flagAlarm | flagTimer);
    return true;
  }

  bool begin() {
    // Normal mode and no clock output, which saves power.
    return boardI2c::writeByte(addresses::rtc, regControl1, 0x00) && boardI2c::writeByte(addresses::rtc, regClockOut, 0x00);
  }

  bool read(timeUtil::DateTime &utc, bool &valid) {
    uint8_t data[7];
    if (!boardI2c::read(addresses::rtc, regSeconds, data, sizeof(data))) {
      return false;
    }
    utc.second = timeUtil::fromBcd(data[0] & 0x7f);
    utc.minute = timeUtil::fromBcd(data[1] & 0x7f);
    utc.hour = timeUtil::fromBcd(data[2] & 0x3f);
    utc.day = timeUtil::fromBcd(data[3] & 0x3f);
    utc.month = timeUtil::fromBcd(data[5] & 0x1f);
    utc.year = 2000 + timeUtil::fromBcd(data[6]);
    valid = (data[0] & 0x80) == 0 && timeUtil::isValid(utc);
    return true;
  }

  bool set(const timeUtil::DateTime &utc) {
    if (!timeUtil::isValid(utc) || utc.year < 2000) {
      return false;
    }
    uint8_t data[7] = {timeUtil::toBcd(utc.second), timeUtil::toBcd(utc.minute), timeUtil::toBcd(utc.hour), timeUtil::toBcd(utc.day), static_cast<uint8_t>(timeUtil::weekday(utc)), timeUtil::toBcd(utc.month), timeUtil::toBcd(utc.year - 2000)};
    return boardI2c::write(addresses::rtc, regSeconds, data, sizeof(data));
  }

  bool setAlarm(int hour, int minute) {
    if (hour < 0 || hour > 23 || minute < 0 || minute > 59) {
      return false;
    }
    // Bit 7 set in the day and weekday registers leaves them out of the comparison.
    uint8_t data[4] = {timeUtil::toBcd(minute), timeUtil::toBcd(hour), 0x80, 0x80};
    uint8_t enables = 0;
    uint8_t flags = 0;
    return boardI2c::write(addresses::rtc, regAlarm, data, sizeof(data)) && readEnables(enables, flags) && writeControl2(enables | enableAlarm, flagAlarm);
  }

  bool clearAlarm() {
    uint8_t data[4] = {0x80, 0x80, 0x80, 0x80};
    uint8_t enables = 0;
    uint8_t flags = 0;
    return boardI2c::write(addresses::rtc, regAlarm, data, sizeof(data)) && readEnables(enables, flags) && writeControl2(enables & ~enableAlarm, flagAlarm);
  }

  bool alarmEnabled(int &hour, int &minute) {
    uint8_t data[2];
    uint8_t enables = 0;
    uint8_t flags = 0;
    if (!readEnables(enables, flags) || (enables & enableAlarm) == 0 || !boardI2c::read(addresses::rtc, regAlarm, data, sizeof(data))) {
      return false;
    }
    minute = timeUtil::fromBcd(data[0] & 0x7f);
    hour = timeUtil::fromBcd(data[1] & 0x3f);
    return true;
  }

  bool startTimer(int seconds) {
    uint8_t enables = 0;
    uint8_t flags = 0;
    if (seconds < 1 || seconds > 255 || !boardI2c::writeByte(addresses::rtc, regTimerControl, 0x00) || !boardI2c::writeByte(addresses::rtc, regTimer, static_cast<uint8_t>(seconds)) || !readEnables(enables, flags)) {
      return false;
    }
    // Enabled with the 1Hz source.
    return writeControl2(enables | enableTimer, flagTimer) && boardI2c::writeByte(addresses::rtc, regTimerControl, 0x82);
  }

  bool takeAlarm() {
    uint8_t enables = 0;
    uint8_t flags = 0;
    if (!readEnables(enables, flags) || (flags & flagAlarm) == 0 || (enables & enableAlarm) == 0) {
      return false;
    }
    return writeControl2(enables, flagAlarm);
  }

  bool takeTimer() {
    uint8_t enables = 0;
    uint8_t flags = 0;
    if (!readEnables(enables, flags) || (flags & flagTimer) == 0 || (enables & enableTimer) == 0) {
      return false;
    }
    boardI2c::writeByte(addresses::rtc, regTimerControl, 0x00);
    return writeControl2(enables & ~enableTimer, flagTimer);
  }
}
