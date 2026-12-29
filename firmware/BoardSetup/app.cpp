#include "app.h"

#include <esp_sntp.h>

#include "board_battery.h"
#include "board_ble.h"
#include "board_buttons.h"
#include "board_display.h"
#include "board_expansion.h"
#include "board_i2c.h"
#include "board_pmu.h"
#include "board_rtc.h"
#include "board_sleep.h"
#include "board_storage.h"
#include "board_touch.h"
#include "board_usb.h"
#include "lvgl_port.h"
#include "settings.h"
#include "time_util.h"
#include "ui.h"
#include "wifi_manager.h"

namespace app {
  static constexpr uint32_t dimAfterMs = 60000;
  static constexpr uint32_t offAfterMs = 300000;
  static const char *const bluetoothName = "T-Display-S3-AMOLED";

  enum class View {
    scanning,
    networks,
    password,
    joining,
    connected,
    failure,
    menu,
    page
  };

  enum class PageId {
    clock,
    power,
    storage,
    bluetooth,
    ports,
    display,
    system,
    touchTest
  };

  static View view = View::scanning;
  static PageId page = PageId::clock;
  static std::vector<wifiLogic::Network> listed;
  static String targetSsid;
  static String targetPassword;
  static bool targetOpen = false;
  static bool targetSave = false;
  static bool targetTyped = false;
  static bool syncWanted = false;
  static volatile bool timeSynced = false;
  static uint32_t lastActivity = 0;
  static uint32_t lastSecond = 0;
  static uint32_t lastTouchRefresh = 0;
  static uint8_t brightness = 200;
  static bool dimmed = false;
  static int confirmButton = -1;
  static String storageResult;
  static String qwiicResult = "not scanned";
  static const char *lastGesture = "none";
  static bool gesturesOn = false;

  static void showPage(PageId id);
  static void goHome();

  static void wake() {
    lastActivity = millis();
    if (!boardDisplay::isOn()) {
      boardDisplay::setPower(true);
    }
    if (dimmed) {
      boardDisplay::setBrightness(brightness);
      dimmed = false;
    }
  }

  // A touch on a dimmed or dark screen only wakes it.
  static bool acceptTouch() {
    bool usable = boardDisplay::isOn() && !dimmed;
    wake();
    return usable;
  }

  static void showList(const String &message) {
    view = View::networks;
    listed = wifiManager::networks();
    ui::showNetworks(listed, wifiManager::connectedSsid().c_str(), wifiManager::savedSsid().c_str(), message.c_str());
  }

  static void showConnected() {
    view = View::connected;
    ui::showConnected(wifiManager::connected() ? wifiManager::connectedSsid().c_str() : wifiManager::savedSsid().c_str(), wifiManager::address().c_str(), wifiManager::rssi());
  }

  static const char *stepText(wifiLogic::Phase phase) {
    switch (phase) {
      case wifiLogic::Phase::leaving:
        return "Preparing";
      case wifiLogic::Phase::authenticating:
        return targetOpen ? "Connecting" : "Checking password";
      case wifiLogic::Phase::addressing:
        return "Getting an address";
      default:
        return "Please wait";
    }
  }

  static void beginJoin(const String &ssid, const String &password, bool save) {
    wake();
    targetSsid = ssid;
    targetPassword = password;
    targetOpen = password.length() == 0;
    targetSave = save;
    targetTyped = false;
    view = View::joining;
    wifiManager::join(ssid, password, save);
    ui::showJoining(ssid.c_str(), stepText(wifiManager::phase()));
  }

  static void showFailure() {
    view = View::failure;
    const char *reason = "The network refused";
    const char *hint = "Try again, or check the router";
    switch (wifiManager::failure()) {
      case wifiLogic::Failure::wrongPassword:
        reason = "Wrong password?";
        hint = "Retry and check the characters";
        break;
      case wifiLogic::Failure::notFound:
        reason = "Network not found";
        hint = "Move closer and scan again";
        break;
      case wifiLogic::Failure::noAddress:
        reason = "No IP address";
        hint = "The router did not answer";
        break;
      case wifiLogic::Failure::timeout:
        reason = "Timed out";
        hint = "Move closer to the router";
        break;
      default:
        break;
    }
    Serial.printf("Join of %s failed: %s\n", targetSsid.c_str(), reason);
    ui::showFailure(targetSsid.c_str(), reason, hint);
  }

  static String sizeText(uint64_t bytes) {
    if (bytes >= 1000000000ULL) {
      return String(bytes / 1000000000.0, 1) + "GB";
    }
    return String(bytes / 1000000.0, 1) + "MB";
  }

  static String volts(int millivolts) {
    return String(millivolts / 1000.0, 2) + "V";
  }

  static ui::Page clockPage() {
    timeUtil::DateTime utc;
    bool valid = false;
    int offset = settings::utcOffsetMinutes();
    String body;
    if (!rtcClock::read(utc, valid)) {
      body = "RTC not responding";
    } else if (!valid) {
      body = "Clock not set\nConnect to Wi-Fi and sync";
    } else {
      timeUtil::DateTime local = timeUtil::fromEpoch(timeUtil::toEpoch(utc) + offset * 60);
      body = String(timeUtil::format(local).c_str()) + "\n" + timeUtil::formatOffset(offset).c_str();
    }
    int hour = 0;
    int minute = 0;
    bool alarm = rtcClock::alarmEnabled(hour, minute);
    if (alarm) {
      timeUtil::DateTime at;
      at.hour = hour;
      at.minute = minute;
      timeUtil::DateTime local = timeUtil::fromEpoch(timeUtil::toEpoch(at) + 86400 + offset * 60);
      char text[24];
      snprintf(text, sizeof(text), "\nAlarm %02d:%02d", local.hour, local.minute);
      body += text;
    } else {
      body += "\nAlarm off";
    }
    return {"Clock", body.c_str(), {"Sync", alarm ? "Alarm off" : "Alarm 1min", "UTC -30min", "UTC +30min"}};
  }

  static ui::Page powerPage() {
    pmu::Status status;
    bool fitted = settings::batteryFitted();
    String body;
    bool otg = false;
    if (pmu::read(status)) {
      otg = status.otgEnabled;
      int millivolts = battery::millivolts();
      if (fitted) {
        body = "Battery " + volts(millivolts) + " (" + String(timeUtil::batteryPercent(millivolts)) + "%)\n";
      } else {
        body = "No battery fitted\n";
      }
      body += status.usbPresent ? "USB " + volts(status.usbMillivolts) : String("On battery");
      body += ", system " + volts(status.systemMillivolts) + "\n";
      body += String(pmu::chargeName(status.charge));
      if (status.charge == pmu::Charge::fastCharge || status.charge == pmu::Charge::preCharge) {
        body += " " + String(status.chargeMilliamps) + "mA";
      }
      body += "\n5V output " + String(status.otgEnabled ? "on" : "off");
      if (status.faults != 0) {
        body += "\nFault 0x" + String(status.faults, HEX);
      }
    } else {
      body = "Charger not responding\nBattery " + volts(battery::millivolts());
    }
    return {"Power", body.c_str(), {pmu::chargingAllowed() ? "Stop charging" : "Allow charging", fitted ? "Battery: yes" : "Battery: no", otg ? "5V out off" : "5V out on", confirmButton == 3 ? "Confirm off" : "Power off"}};
  }

  static ui::Page storagePage() {
    storage::Volume card = storage::sdInfo();
    storage::Volume flash = storage::flashInfo();
    String body = card.mounted ? "microSD " + sizeText(card.totalBytes) + ", " + sizeText(card.usedBytes) + " used" : String("microSD not mounted");
    body += "\n";
    body += flash.mounted ? "Flash " + sizeText(flash.totalBytes) + ", " + sizeText(flash.usedBytes) + " used" : String("Flash not formatted");
    body += "\n" + storageResult;
    return {"Storage", body.c_str(), {card.mounted ? "Unmount SD" : "Mount SD", "Test SD", "Test flash", confirmButton == 3 ? "Confirm erase" : "Format flash"}};
  }

  static ui::Page bluetoothPage() {
    String body;
    if (!bluetooth::running()) {
      body = "Off";
    } else {
      body = String(bluetooth::connected() ? "Connected" : "Advertising") + " as\n" + bluetoothName;
      if (bluetooth::scanning()) {
        body += "\nScanning..";
      } else {
        body += "\n" + bluetooth::scanSummary(8);
      }
    }
    return {"Bluetooth LE", body.c_str(), {bluetooth::running() ? "Turn off" : "Turn on", "Scan"}};
  }

  static ui::Page portsPage() {
    String body = "USB " + String(boardUsb::modeName()) + (boardUsb::hostConnected() ? ", host" : ", no host");
    body += "\nQwiic (IO43/44): " + qwiicResult;
    body += "\nHeader GPIO 1 2 3 5 18\n21 42 45 46 47 48";
    return {"Ports", body.c_str(), {"Scan Qwiic", boardUsb::keyboardAvailable() ? "Type test" : ""}};
  }

  static ui::Page displayPage() {
    String body = String(boardDisplay::controllerName()) + " 466 x 466\nBrightness " + String(brightness * 100 / 255) + "%\nDims after 1min\nTurns off after 5min";
    return {"Display", body.c_str(), {"Dimmer", "Brighter", "Touch test"}};
  }

  static ui::Page systemPage() {
    uint32_t seconds = millis() / 1000;
    char uptime[24];
    snprintf(uptime, sizeof(uptime), "%lu:%02lu:%02lu", static_cast<unsigned long>(seconds / 3600), static_cast<unsigned long>(seconds / 60 % 60), static_cast<unsigned long>(seconds % 60));
    String body = String(ESP.getChipModel()) + " " + String(ESP.getCpuFreqMHz()) + "MHz\n";
    body += "Heap " + String(ESP.getFreeHeap() / 1024) + "KB free\n";
    body += "PSRAM " + String(ESP.getFreePsram() / 1024) + "KB free\n";
    body += "Up " + String(uptime) + "\nStart: " + power::wakeReason();
    return {"System", body.c_str(), {"Light sleep", "Deep sleep", "Sleep 60s", "Restart"}};
  }

  static ui::Page touchPage() {
    touchPanel::Point point;
    String body;
    if (lvglPort::touching(point)) {
      body = "x " + String(point.x) + "  y " + String(point.y);
      ui::markTouch(point.x, point.y);
    } else {
      body = "A dot marks each touch";
    }
    const char *gesture = touchPanel::gesture();
    if (strcmp(gesture, "none") != 0) {
      lastGesture = gesture;
    }
    body += "\nGesture: " + String(lastGesture) + "\nController 0x" + String(touchPanel::deviceId(), HEX);
    return {"Touch test", body.c_str(), {}};
  }

  static ui::Page buildPage(PageId id) {
    switch (id) {
      case PageId::clock:
        return clockPage();
      case PageId::power:
        return powerPage();
      case PageId::storage:
        return storagePage();
      case PageId::bluetooth:
        return bluetoothPage();
      case PageId::ports:
        return portsPage();
      case PageId::display:
        return displayPage();
      case PageId::system:
        return systemPage();
      default:
        return touchPage();
    }
  }

  static void showPage(PageId id) {
    view = View::page;
    page = id;
    confirmButton = -1;
    ui::showPage(buildPage(id));
  }

  static void refreshPage() {
    ui::updatePage(buildPage(page));
  }

  static void showMenu() {
    view = View::menu;
    ui::showMenu({"Clock", "Power", "Storage", "Bluetooth", "Ports", "Display", "System", "Wi-Fi"});
  }

  static void goHome() {
    if (wifiManager::connected()) {
      showConnected();
    } else if (!listed.empty()) {
      showList("");
    } else {
      scanNetworks();
    }
  }

  static void clockButton(int button) {
    if (button == 0) {
      if (wifiManager::connected()) {
        syncClock();
        ui::showNotice("Asking time servers");
      } else {
        ui::showNotice("Connect to Wi-Fi first");
      }
    } else if (button == 1) {
      int hour = 0;
      int minute = 0;
      if (rtcClock::alarmEnabled(hour, minute)) {
        rtcClock::clearAlarm();
      } else {
        timeUtil::DateTime utc;
        bool valid = false;
        if (rtcClock::read(utc, valid) && valid) {
          timeUtil::DateTime next = timeUtil::fromEpoch(timeUtil::toEpoch(utc) + 60);
          rtcClock::setAlarm(next.hour, next.minute);
        } else {
          ui::showNotice("Set the clock first");
        }
      }
    } else {
      int offset = settings::utcOffsetMinutes() + (button == 2 ? -30 : 30);
      settings::setUtcOffsetMinutes(constrain(offset, -720, 840));
    }
  }

  static void powerButton(int button) {
    if (button == 0) {
      pmu::setChargingAllowed(!pmu::chargingAllowed());
    } else if (button == 1) {
      setBatteryFitted(!settings::batteryFitted());
    } else if (button == 2) {
      pmu::Status status;
      if (pmu::read(status) && !pmu::setOtg(!status.otgEnabled)) {
        ui::showNotice("Unplug USB first");
      }
    } else if (confirmButton != 3) {
      confirmButton = 3;
      return;
    } else if (!pmu::powerOff()) {
      ui::showNotice("Unplug USB to power off");
    }
    confirmButton = -1;
  }

  static void storageButton(int button) {
    if (button == 0) {
      if (storage::sdInfo().mounted) {
        storage::unmountSd();
        storageResult = "";
      } else {
        storageResult = storage::mountSd() ? "microSD mounted" : "No card or unreadable";
      }
    } else if (button == 1) {
      storageResult = storage::testSd() ? "microSD test passed" : "microSD test failed";
    } else if (button == 2) {
      storageResult = storage::testFlash() ? "Flash test passed" : "Flash test failed";
    } else if (confirmButton != 3) {
      confirmButton = 3;
      storageResult = "Formatting erases all files";
      return;
    } else {
      storageResult = storage::formatFlash() ? "Flash formatted" : "Format failed";
    }
    confirmButton = -1;
  }

  static void bluetoothButton(int button) {
    if (button == 1) {
      if (!bluetooth::startScan(bluetoothName)) {
        ui::showNotice("Scan did not start");
      }
    } else if (bluetooth::running()) {
      bluetooth::stop();
    } else if (!bluetooth::start(bluetoothName)) {
      ui::showNotice("Bluetooth did not start");
    }
  }

  static void portsButton(int button) {
    if (button == 0) {
      qwiicResult = expansion::scanQwiic();
    } else if (!boardUsb::type("Hello from T-Display S3 AMOLED\n")) {
      ui::showNotice("No USB host");
    }
  }

  static void systemButton(int button) {
    if (button == 0) {
      lightSleep(0);
    } else if (button == 1) {
      deepSleep(0);
    } else if (button == 2) {
      deepSleep(60);
    } else {
      ESP.restart();
    }
  }

  class Screens: public ui::Handler {
    public:
      void onScan() override {
        scanNetworks();
      }

      void onSelectNetwork(size_t index) override {
        if (index >= listed.size()) {
          return;
        }
        const wifiLogic::Network &network = listed[index];
        String ssid = network.ssid.c_str();
        if (network.security == wifiLogic::Security::unsupported) {
          ui::showNotice("Enterprise and WEP are not supported");
        } else if (wifiManager::connected() && wifiManager::connectedSsid() == ssid) {
          showConnected();
        } else if (network.security == wifiLogic::Security::open) {
          beginJoin(ssid, "", true);
        } else if (ssid == wifiManager::savedSsid() && wifiManager::savedPassword().length() > 0) {
          beginJoin(ssid, wifiManager::savedPassword(), true);
        } else {
          view = View::password;
          targetSsid = ssid;
          targetOpen = false;
          ui::showPassword(network.ssid, "");
        }
      }

      void onJoin(const std::string &password) override {
        beginJoin(targetSsid, password.c_str(), true);
        targetTyped = true;
      }

      void onCancel() override {
        if (view == View::joining) {
          wifiManager::cancel();
          scanNetworks();
        } else {
          goHome();
        }
      }

      void onRetry() override {
        if (targetOpen) {
          beginJoin(targetSsid, "", true);
        } else if (targetTyped || wifiManager::failure() == wifiLogic::Failure::wrongPassword) {
          // A saved password is never put on screen, where it could be revealed.
          view = View::password;
          ui::showPassword(targetSsid.c_str(), targetTyped ? targetPassword.c_str() : "");
        } else {
          beginJoin(targetSsid, targetPassword, targetSave);
        }
      }

      void onForget() override {
        forgetNetwork();
        ui::showNotice("Network forgotten");
      }

      void onNetworks() override {
        scanNetworks();
      }

      void onDevice() override {
        showMenu();
      }

      void onMenu(int item) override {
        if (item == 7) {
          goHome();
        } else {
          showPage(static_cast<PageId>(item));
        }
      }

      void onPageButton(int button) override {
        switch (page) {
          case PageId::clock:
            clockButton(button);
            break;
          case PageId::power:
            powerButton(button);
            break;
          case PageId::storage:
            storageButton(button);
            break;
          case PageId::bluetooth:
            bluetoothButton(button);
            break;
          case PageId::ports:
            portsButton(button);
            break;
          case PageId::display:
            if (button == 2) {
              lastGesture = "none";
              showPage(PageId::touchTest);
              return;
            }
            app::setBrightness(static_cast<uint8_t>(constrain(brightness + (button == 0 ? -40 : 40), 15, 255)));
            break;
          case PageId::system:
            systemButton(button);
            break;
          default:
            break;
        }
        if (view == View::page) {
          refreshPage();
        }
      }

      void onBack() override {
        if (view == View::page && page == PageId::touchTest) {
          showPage(PageId::display);
        } else if (view == View::page) {
          showMenu();
        } else {
          goHome();
        }
      }
  };

  static Screens screens;

  static void onTimeSync(struct timeval *value) {
    timeSynced = true;
  }

  void begin() {
    boardI2c::begin();
    battery::begin();
    buttons::begin();
    pmu::begin(settings::batteryFitted());
    rtcClock::begin();
    storage::mountSd();
    storage::mountFlash();
    boardUsb::begin();
    brightness = settings::brightness();
    boardDisplay::setBrightness(brightness);
    if (!boardDisplay::begin()) {
      Serial.println("Display initialization failed; the serial console still works");
    }
    // After the display, which powers the touch controller.
    touchPanel::begin();
    // Started even without a panel, because the screens need LVGL; drawing is then skipped.
    if (!lvglPort::begin(acceptTouch)) {
      Serial.println("No memory for the display buffer");
    }
    ui::begin(screens);
    sntp_set_time_sync_notification_cb(onTimeSync);
    wifiManager::begin();
    lastActivity = millis();
    if (wifiManager::savedSsid().length() > 0) {
      beginJoin(wifiManager::savedSsid(), wifiManager::savedPassword(), false);
    } else {
      scanNetworks();
    }
  }

  static void updateButtons() {
    switch (buttons::poll()) {
      case buttons::Event::shortPress:
        if (boardDisplay::isOn() && !dimmed) {
          boardDisplay::setPower(false);
        } else {
          wake();
        }
        break;
      case buttons::Event::longPress:
        wake();
        if (wifiManager::joining()) {
          wifiManager::cancel();
        }
        showMenu();
        break;
      default:
        break;
    }
  }

  static void updateIdle() {
    if (view == View::joining || view == View::scanning) {
      return;
    }
    uint32_t idle = millis() - lastActivity;
    if (idle >= offAfterMs) {
      boardDisplay::setPower(false);
    } else if (idle >= dimAfterMs && boardDisplay::isOn() && !dimmed) {
      boardDisplay::setBrightness(brightness / 6);
      dimmed = true;
    }
  }

  static void updateEverySecond() {
    pmu::update();
    if (rtcClock::takeAlarm()) {
      wake();
      ui::showNotice("RTC alarm");
      Serial.println("RTC alarm");
    }
    if (rtcClock::takeTimer()) {
      wake();
      ui::showNotice("RTC timer finished");
      Serial.println("RTC timer finished");
    }
    if (bluetooth::running() && settings::batteryFitted()) {
      bluetooth::setBatteryLevel(timeUtil::batteryPercent(battery::millivolts()));
    }
    if (view == View::connected) {
      ui::setConnectionDetail(wifiManager::address().c_str(), wifiManager::rssi());
    } else if (view == View::page && page != PageId::touchTest) {
      refreshPage();
    }
  }

  static void updateClockSync() {
    if (syncWanted && wifiManager::connected()) {
      syncWanted = false;
      configTime(0, 0, "pool.ntp.org", "time.nist.gov");
    }
    if (timeSynced) {
      timeSynced = false;
      if (rtcClock::set(timeUtil::fromEpoch(time(nullptr)))) {
        Serial.println("RTC set from the network time");
      }
    }
  }

  void update() {
    wifiManager::update();
    bool succeeded = false;
    if (wifiManager::takeScanResult(succeeded) && view == View::scanning) {
      showList(succeeded ? "" : "Scan failed; try again");
    }
    if (view == View::joining) {
      ui::setJoiningStep(stepText(wifiManager::phase()));
    }
    if (wifiManager::takeJoinResult()) {
      wake();
      if (wifiManager::phase() == wifiLogic::Phase::connected) {
        syncClock();
        showConnected();
        Serial.printf("Joined %s, address %s, %s\n", targetSsid.c_str(), wifiManager::address().c_str(), wifiManager::savedSsid() == targetSsid ? "saved" : "not saved");
        if (targetSave) {
          ui::showNotice(wifiManager::savedSsid() == targetSsid ? "Network saved" : "Connected, but not saved");
        }
      } else {
        showFailure();
      }
    }
    updateButtons();
    updateIdle();
    updateClockSync();
    uint32_t now = millis();
    bool wantGestures = view == View::page && page == PageId::touchTest;
    if (wantGestures != gesturesOn) {
      gesturesOn = wantGestures;
      touchPanel::setGestureMode(wantGestures);
    }
    if (wantGestures && now - lastTouchRefresh >= 100) {
      lastTouchRefresh = now;
      refreshPage();
    }
    if (now - lastSecond >= 1000) {
      lastSecond = now;
      updateEverySecond();
    }
    lvglPort::update();
  }

  void scanNetworks() {
    wake();
    view = View::scanning;
    ui::showScanning();
    wifiManager::startScan();
  }

  void joinNetwork(const String &ssid, const String &password) {
    beginJoin(ssid, password, true);
  }

  void forgetNetwork() {
    wifiManager::forget();
    scanNetworks();
  }

  void syncClock() {
    syncWanted = true;
  }

  void setBatteryFitted(bool fitted) {
    settings::setBatteryFitted(fitted);
    pmu::setBatteryFitted(fitted);
  }

  void setBrightness(uint8_t level) {
    brightness = level;
    settings::setBrightness(level);
    boardDisplay::setBrightness(level);
    dimmed = false;
  }

  void lightSleep(uint32_t seconds) {
    bluetooth::stop();
    boardDisplay::setPower(false);
    Serial.flush();
    power::lightSleep(seconds);
    buttons::begin();
    wake();
  }

  void deepSleep(uint32_t seconds) {
    bluetooth::stop();
    storage::unmountSd();
    boardDisplay::setPower(false);
    Serial.flush();
    power::deepSleep(seconds);
  }
}
