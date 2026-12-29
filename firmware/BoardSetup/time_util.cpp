#include "time_util.h"

#include <stdio.h>
#include <stdlib.h>

namespace timeUtil {
  static bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
  }

  static int daysInMonth(int year, int month) {
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year)) {
      return 29;
    }
    return days[month - 1];
  }

  bool isValid(const DateTime &value) {
    if (value.year < 1970 || value.year > 2099 || value.month < 1 || value.month > 12) {
      return false;
    }
    if (value.day < 1 || value.day > daysInMonth(value.year, value.month)) {
      return false;
    }
    return value.hour >= 0 && value.hour < 24 && value.minute >= 0 && value.minute < 60 && value.second >= 0 && value.second < 60;
  }

  // Days since 1970-01-01 for a proleptic Gregorian date.
  static int64_t daysFromCivil(int year, int month, int day) {
    year -= month <= 2;
    int64_t era = (year >= 0 ? year : year - 399) / 400;
    int64_t yearOfEra = year - era * 400;
    int64_t dayOfYear = (153 * (month > 2 ? month - 3 : month + 9) + 2) / 5 + day - 1;
    int64_t dayOfEra = yearOfEra * 365 + yearOfEra / 4 - yearOfEra / 100 + dayOfYear;
    return era * 146097 + dayOfEra - 719468;
  }

  int64_t toEpoch(const DateTime &utc) {
    return daysFromCivil(utc.year, utc.month, utc.day) * 86400 + utc.hour * 3600 + utc.minute * 60 + utc.second;
  }

  DateTime fromEpoch(int64_t epoch) {
    int64_t days = epoch / 86400;
    int64_t secondsOfDay = epoch % 86400;
    if (secondsOfDay < 0) {
      secondsOfDay += 86400;
      days -= 1;
    }
    days += 719468;
    int64_t era = (days >= 0 ? days : days - 146096) / 146097;
    int64_t dayOfEra = days - era * 146097;
    int64_t yearOfEra = (dayOfEra - dayOfEra / 1460 + dayOfEra / 36524 - dayOfEra / 146096) / 365;
    int64_t dayOfYear = dayOfEra - (365 * yearOfEra + yearOfEra / 4 - yearOfEra / 100);
    int64_t monthIndex = (5 * dayOfYear + 2) / 153;
    DateTime result;
    result.day = static_cast<int>(dayOfYear - (153 * monthIndex + 2) / 5 + 1);
    result.month = static_cast<int>(monthIndex < 10 ? monthIndex + 3 : monthIndex - 9);
    result.year = static_cast<int>(yearOfEra + era * 400 + (result.month <= 2));
    result.hour = static_cast<int>(secondsOfDay / 3600);
    result.minute = static_cast<int>(secondsOfDay / 60 % 60);
    result.second = static_cast<int>(secondsOfDay % 60);
    return result;
  }

  int weekday(const DateTime &value) {
    int64_t days = daysFromCivil(value.year, value.month, value.day);
    return static_cast<int>(((days % 7) + 11) % 7);
  }

  bool parse(const std::string &text, DateTime &out) {
    DateTime value;
    char extra = 0;
    if (sscanf(text.c_str(), "%d-%d-%d %d:%d:%d%c", &value.year, &value.month, &value.day, &value.hour, &value.minute, &value.second, &extra) != 6 || !isValid(value)) {
      return false;
    }
    out = value;
    return true;
  }

  std::string format(const DateTime &value) {
    char buffer[48];
    snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d %02d:%02d:%02d", value.year, value.month, value.day, value.hour, value.minute, value.second);
    return buffer;
  }

  std::string formatOffset(int offsetMinutes) {
    char buffer[16];
    int magnitude = abs(offsetMinutes);
    snprintf(buffer, sizeof(buffer), "UTC%c%02d:%02d", offsetMinutes < 0 ? '-' : '+', magnitude / 60, magnitude % 60);
    return buffer;
  }

  uint8_t toBcd(int value) {
    return static_cast<uint8_t>(((value / 10) << 4) | (value % 10));
  }

  int fromBcd(uint8_t value) {
    return (value >> 4) * 10 + (value & 0x0f);
  }

  int batteryPercent(int millivolts) {
    static const int points[][2] = {{3300, 0}, {3600, 8}, {3700, 25}, {3750, 40}, {3800, 52}, {3900, 68}, {4000, 80}, {4100, 90}, {4200, 100}};
    const int count = static_cast<int>(sizeof(points) / sizeof(points[0]));
    if (millivolts <= points[0][0]) {
      return 0;
    }
    for (int index = 1; index < count; index++) {
      if (millivolts <= points[index][0]) {
        int span = points[index][0] - points[index - 1][0];
        return points[index - 1][1] + (millivolts - points[index - 1][0]) * (points[index][1] - points[index - 1][1]) / span;
      }
    }
    return 100;
  }
}
