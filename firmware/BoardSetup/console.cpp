#include "console.h"

#include <Arduino.h>
#include <esp_system.h>

#include "app.h"
#include "board_battery.h"
#include "board_ble.h"
#include "board_buttons.h"
#include "board_expansion.h"
#include "board_i2c.h"
#include "board_pmu.h"
#include "board_rtc.h"
#include "board_sleep.h"
#include "board_storage.h"
#include "board_touch.h"
#include "board_usb.h"
#include "settings.h"
#include "time_util.h"
#include "wifi_manager.h"

namespace console {
  static constexpr size_t lineLimit = 160;
  static const char *const bluetoothName = "T-Display-S3-AMOLED";

  static String line;

  // Removes and returns the first word of text.
  static String take(String &text) {
    text.trim();
    int space = text.indexOf(' ');
    String word = space < 0 ? text : text.substring(0, space);
    text = space < 0 ? String() : text.substring(space + 1);
    text.trim();
    return word;
  }

  static void help() {
    Serial.println("wifi scan | list | join <ssid> [password] | status | forget   (quote an SSID that has spaces)");
    Serial.println("rtc | rtc set YYYY-MM-DD HH:MM:SS (UTC) | rtc sync | rtc alarm HH:MM|off | rtc timer <1-255>");
    Serial.println("pmu | pmu charge on|off | pmu fitted yes|no | pmu otg on|off | pmu off");
    Serial.println("battery | button | touch | touch gestures on|off | i2c");
    Serial.println("sd mount|unmount|list|test | flash test|format");
    Serial.println("ble on|off|scan|results");
    Serial.println("usb | usb type <text> | qwiic | gpio read <n> | gpio write <n> 0|1");
    Serial.println("brightness <15-255> | sleep light|deep [seconds] | system | restart");
  }

  static void wifiCommand(String arguments) {
    String action = take(arguments);
    if (action == "scan") {
      app::scanNetworks();
    } else if (action == "list") {
      for (const wifiLogic::Network &network: wifiManager::networks()) {
        const char *security = network.security == wifiLogic::Security::open ? "open" : network.security == wifiLogic::Security::password ? "password" : "unsupported";
        Serial.printf("%4ddBm  %-11s  %s\n", network.rssi, security, network.ssid.c_str());
      }
    } else if (action == "join") {
      String ssid;
      if (arguments.startsWith("\"")) {
        int end = arguments.indexOf('"', 1);
        if (end < 0) {
          Serial.println("Missing closing quote");
          return;
        }
        ssid = arguments.substring(1, end);
        arguments = arguments.substring(end + 1);
        arguments.trim();
      } else {
        ssid = take(arguments);
      }
      if (ssid.length() == 0 || (arguments.length() > 0 && !wifiLogic::isValidPassword(wifiLogic::Security::password, arguments.c_str()))) {
        Serial.println("Give a network name and, unless it is open, a password of 8 to 63 characters");
        return;
      }
      app::joinNetwork(ssid, arguments);
    } else if (action == "forget") {
      app::forgetNetwork();
    } else {
      Serial.printf("Connected: %s, address %s, %ddBm, saved: %s\n", wifiManager::connected() ? wifiManager::connectedSsid().c_str() : "no", wifiManager::address().c_str(), wifiManager::rssi(), wifiManager::savedSsid().c_str());
    }
  }

  static void rtcCommand(String arguments) {
    String action = take(arguments);
    bool done = true;
    if (action == "set") {
      timeUtil::DateTime value;
      done = timeUtil::parse(arguments.c_str(), value) && rtcClock::set(value);
    } else if (action == "sync") {
      app::syncClock();
    } else if (action == "alarm") {
      if (arguments == "off") {
        done = rtcClock::clearAlarm();
      } else {
        int colon = arguments.indexOf(':');
        done = colon > 0 && rtcClock::setAlarm(arguments.substring(0, colon).toInt(), arguments.substring(colon + 1).toInt());
      }
    } else if (action == "timer") {
      done = rtcClock::startTimer(arguments.toInt());
    } else {
      timeUtil::DateTime utc;
      bool valid = false;
      done = rtcClock::read(utc, valid);
      if (done) {
        Serial.printf("%s UTC%s\n", timeUtil::format(utc).c_str(), valid ? "" : " (not set)");
      }
    }
    Serial.println(done ? "OK" : "Failed");
  }

  static void pmuCommand(String arguments) {
    String action = take(arguments);
    bool on = arguments == "on" || arguments == "yes";
    bool switches = action == "charge" || action == "fitted" || action == "otg";
    if (switches && !on && arguments != "off" && arguments != "no") {
      help();
      return;
    }
    bool done = true;
    if (action == "charge") {
      pmu::setChargingAllowed(on);
    } else if (action == "fitted") {
      app::setBatteryFitted(on);
    } else if (action == "otg") {
      done = pmu::setOtg(on);
    } else if (action == "off") {
      done = pmu::powerOff();
    } else {
      pmu::Status status;
      done = pmu::read(status);
      if (done) {
        Serial.printf("power good %d, USB %d %dmV, system %dmV, battery %dmV\n", status.powerGood, status.usbPresent, status.usbMillivolts, status.systemMillivolts, status.batteryMillivolts);
        Serial.printf("charge: %s (%dmA), enabled %d, battery switch off %d, OTG %d, faults 0x%02x, battery fitted %d\n", pmu::chargeName(status.charge), status.chargeMilliamps, status.chargingEnabled, status.batterySwitchOff, status.otgEnabled, status.faults, settings::batteryFitted());
      }
    }
    Serial.println(done ? "OK" : "Failed (power off and OTG need USB unplugged)");
  }

  static void storageCommand(const String &device, const String &action) {
    bool done = true;
    if (device == "flash") {
      done = action == "format" ? storage::formatFlash() : storage::testFlash();
    } else if (action == "mount") {
      done = storage::mountSd();
    } else if (action == "unmount") {
      storage::unmountSd();
    } else if (action == "test") {
      done = storage::testSd();
    } else {
      done = storage::listSd(Serial);
    }
    Serial.println(done ? "OK" : "Failed");
  }

  static void bleCommand(const String &action) {
    if (action == "on") {
      Serial.println(bluetooth::start(bluetoothName) ? "OK" : "Failed");
    } else if (action == "off") {
      bluetooth::stop();
    } else if (action == "scan") {
      Serial.println(bluetooth::startScan(bluetoothName) ? "Scanning; then send: ble results" : "Failed");
    } else {
      Serial.print(bluetooth::scanSummary(30));
    }
  }

  static void gpioCommand(String arguments) {
    String action = take(arguments);
    int pin = take(arguments).toInt();
    if (action == "write") {
      Serial.println(expansion::writePin(pin, arguments.toInt() != 0) ? "OK" : "Not a free header pin");
    } else {
      int value = expansion::readPin(pin);
      if (value < 0) {
        Serial.println("Not a free header pin");
      } else {
        Serial.println(value);
      }
    }
  }

  static void run(String arguments) {
    String command = take(arguments);
    if (command == "wifi") {
      wifiCommand(arguments);
    } else if (command == "rtc") {
      rtcCommand(arguments);
    } else if (command == "pmu") {
      pmuCommand(arguments);
    } else if (command == "battery") {
      int millivolts = battery::millivolts();
      if (settings::batteryFitted()) {
        Serial.printf("%dmV, about %d%%\n", millivolts, timeUtil::batteryPercent(millivolts));
      } else {
        Serial.printf("No battery fitted, %dmV\n", millivolts);
      }
    } else if (command == "button") {
      Serial.println(buttons::pressed() ? "BOOT pressed" : "BOOT released");
    } else if (command == "touch" && arguments.startsWith("gestures ")) {
      take(arguments);
      Serial.println(touchPanel::setGestureMode(arguments == "on") ? "OK" : "Touch controller did not answer");
    } else if (command == "touch") {
      touchPanel::Point point;
      if (touchPanel::read(point)) {
        Serial.printf("x %d, y %d (controller %d, %d), gesture %s, chip 0x%02x\n", point.x, point.y, point.rawX, point.rawY, touchPanel::gesture(), touchPanel::deviceId());
      } else {
        Serial.printf("No finger, gesture %s, chip 0x%02x\n", touchPanel::gesture(), touchPanel::deviceId());
      }
    } else if (command == "i2c") {
      for (uint8_t address = 0x08; address < 0x78; address++) {
        if (boardI2c::probe(address)) {
          Serial.printf("0x%02x\n", address);
        }
      }
    } else if (command == "sd" || command == "flash") {
      storageCommand(command, arguments);
    } else if (command == "ble") {
      bleCommand(arguments);
    } else if (command == "usb") {
      if (take(arguments) == "type") {
        Serial.println(boardUsb::type(arguments) ? "OK" : "Needs the USB-OTG (TinyUSB) mode and a host");
      } else {
        Serial.printf("USB mode %s, host %s\n", boardUsb::modeName(), boardUsb::hostConnected() ? "attached" : "not attached");
      }
    } else if (command == "qwiic") {
      Serial.println(expansion::scanQwiic());
    } else if (command == "gpio") {
      gpioCommand(arguments);
    } else if (command == "brightness") {
      app::setBrightness(static_cast<uint8_t>(constrain(arguments.toInt(), 15, 255)));
    } else if (command == "sleep") {
      String kind = take(arguments);
      if (kind == "deep") {
        app::deepSleep(arguments.toInt());
      } else {
        app::lightSleep(arguments.toInt());
      }
    } else if (command == "system") {
      Serial.printf("up %lus, reset reason %d, woken by %s, heap %uKB, PSRAM %uKB free\n", static_cast<unsigned long>(millis() / 1000), static_cast<int>(esp_reset_reason()), power::wakeReason(), static_cast<unsigned>(ESP.getFreeHeap() / 1024), static_cast<unsigned>(ESP.getFreePsram() / 1024));
    } else if (command == "restart") {
      ESP.restart();
    } else {
      help();
    }
  }

  void update() {
    while (Serial.available() > 0) {
      char character = static_cast<char>(Serial.read());
      if (character == '\n' || character == '\r') {
        if (line.length() > 0) {
          run(line);
          line = "";
        }
      } else if (line.length() < lineLimit) {
        line += character;
      }
    }
  }
}
