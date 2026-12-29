#pragma once

#include <stdint.h>
#include <string>

// Calendar, BCD and battery helpers. No hardware access, so they can be tested on a computer.
namespace timeUtil {
  struct DateTime {
    int year = 2000;
    int month = 1;
    int day = 1;
    int hour = 0;
    int minute = 0;
    int second = 0;
  };

  bool isValid(const DateTime &value);
  int64_t toEpoch(const DateTime &utc);
  DateTime fromEpoch(int64_t epoch);
  int weekday(const DateTime &value);
  // Accepts "YYYY-MM-DD HH:MM:SS".
  bool parse(const std::string &text, DateTime &out);
  std::string format(const DateTime &value);
  std::string formatOffset(int offsetMinutes);
  uint8_t toBcd(int value);
  int fromBcd(uint8_t value);
  // Approximate charge of a single Li-ion cell from its resting voltage.
  int batteryPercent(int millivolts);
}
