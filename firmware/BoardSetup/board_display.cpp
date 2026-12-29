#include "board_display.h"

#include <Arduino.h>
#include <Arduino_GFX_Library.h>

#include "board_config.h"

namespace boardDisplay {
  static Arduino_ESP32QSPI bus(pins::displayCs, pins::displayClock, pins::displayD0, pins::displayD1, pins::displayD2, pins::displayD3);
#if DISPLAY_CO5300
  static Arduino_CO5300 panel(&bus, pins::displayReset, 0, screenSize, screenSize, 6, 0, 0, 0);
#else
  static Arduino_SH8601 panel(&bus, pins::displayReset, 0, screenSize, screenSize);
#endif
  static bool ready = false;
  static bool powered = false;
  static uint8_t brightness = 200;

  bool begin() {
    pinMode(pins::displayEnable, OUTPUT);
    digitalWrite(pins::displayEnable, HIGH);
    delay(20);
    // The SH8601 datasheet allows QSPI writes up to 50MHz; 40MHz is the nearest rate below that the ESP32-S3 can make.
    ready = panel.begin(40000000);
    if (ready) {
      panel.fillScreen(0x0000);
      panel.setBrightness(brightness);
      powered = true;
    }
    return ready;
  }

  void draw(int x, int y, int width, int height, uint16_t *pixels) {
    if (ready) {
      panel.draw16bitRGBBitmap(x, y, pixels, width, height);
    }
  }

  void setBrightness(uint8_t level) {
    brightness = level;
    if (ready && powered) {
      panel.setBrightness(level);
    }
  }

  void setPower(bool on) {
    if (!ready || on == powered) {
      return;
    }
    powered = on;
    if (on) {
      panel.displayOn();
      panel.setBrightness(brightness);
    } else {
      panel.setBrightness(0);
      panel.displayOff();
    }
  }

  bool isOn() {
    return powered;
  }

  const char *controllerName() {
    return DISPLAY_CO5300 ? "CO5300" : "SH8601";
  }
}
