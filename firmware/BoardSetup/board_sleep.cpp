#include "board_sleep.h"

#include <Arduino.h>
#include <driver/gpio.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>

#include "board_config.h"
#include "board_usb.h"

namespace power {
  static constexpr gpio_num_t bootPin = static_cast<gpio_num_t>(pins::boot);

  // Sleeping while BOOT is held would wake immediately.
  static void waitForRelease() {
    uint32_t start = millis();
    while (digitalRead(pins::boot) == LOW && millis() - start < 5000) {
      delay(10);
    }
    delay(50);
  }

  void lightSleep(uint32_t seconds) {
    waitForRelease();
    gpio_wakeup_enable(bootPin, GPIO_INTR_LOW_LEVEL);
    esp_sleep_enable_gpio_wakeup();
    if (seconds > 0) {
      esp_sleep_enable_timer_wakeup(static_cast<uint64_t>(seconds) * 1000000);
    }
    esp_light_sleep_start();
    gpio_wakeup_disable(bootPin);
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
#if ARDUINO_USB_MODE && ARDUINO_USB_CDC_ON_BOOT
    // The serial port stops sending after sleep until the computer enumerates it again.
    Serial.end();
    delay(100);
    boardUsb::beginSerial();
#endif
  }

  void deepSleep(uint32_t seconds) {
    digitalWrite(pins::displayEnable, LOW);
    waitForRelease();
    rtc_gpio_pullup_en(bootPin);
    rtc_gpio_pulldown_dis(bootPin);
    esp_sleep_enable_ext0_wakeup(bootPin, 0);
    if (seconds > 0) {
      esp_sleep_enable_timer_wakeup(static_cast<uint64_t>(seconds) * 1000000);
    }
    esp_deep_sleep_start();
  }

  const char *wakeReason() {
    switch (esp_sleep_get_wakeup_cause()) {
      case ESP_SLEEP_WAKEUP_EXT0:
        return "BOOT button";
      case ESP_SLEEP_WAKEUP_TIMER:
        return "timer";
      case ESP_SLEEP_WAKEUP_GPIO:
        return "GPIO";
      default:
        return "power on or reset";
    }
  }
}
