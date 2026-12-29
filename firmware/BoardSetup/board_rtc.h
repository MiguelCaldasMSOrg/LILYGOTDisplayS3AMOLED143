#pragma once

#include "time_util.h"

// PCF8563 real-time clock. It is kept in UTC and has a backup cell.
namespace rtcClock {
  bool begin();
  // valid is false when the clock lost power and has not been set since.
  bool read(timeUtil::DateTime &utc, bool &valid);
  bool set(const timeUtil::DateTime &utc);
  // Daily alarm at a UTC hour and minute.
  bool setAlarm(int hour, int minute);
  bool clearAlarm();
  bool alarmEnabled(int &hour, int &minute);
  // One-shot countdown of 1 to 255 seconds.
  bool startTimer(int seconds);
  // Returns true once for each alarm or timer expiry and clears the flag.
  bool takeAlarm();
  bool takeTimer();
}
