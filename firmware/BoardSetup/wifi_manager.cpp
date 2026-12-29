#include "wifi_manager.h"

#include <WiFi.h>
#include <esp_wifi.h>

#include "settings.h"

namespace wifiManager {
  static constexpr uint32_t scanTimeoutMs = 15000;
  static constexpr uint32_t scanRetryMs = 200;

  class StationRadio: public wifiLogic::Radio {
    public:
      bool linkUp() override {
        wifi_ap_record_t record;
        return esp_wifi_sta_get_ap_info(&record) == ESP_OK;
      }

      void leave() override {
        WiFi.STA.setAutoReconnect(false);
        WiFi.STA.disconnect();
      }

      bool join(const std::string &ssid, const std::string &password) override {
        // Accept WPA as well as WPA2 and WPA3 networks.
        WiFi.STA.setMinSecurity(password.empty() ? WIFI_AUTH_OPEN : WIFI_AUTH_WPA_PSK);
        return WiFi.STA.connect(ssid.c_str(), password.c_str());
      }

      void retry() override {
        esp_wifi_connect();
      }

      bool connectedTo(const std::string &ssid) override {
        wifi_ap_record_t record;
        if (esp_wifi_sta_get_ap_info(&record) != ESP_OK || ssid != reinterpret_cast<const char *>(record.ssid)) {
          return false;
        }
        return static_cast<uint32_t>(WiFi.STA.localIP()) != 0;
      }
  };

  enum class EventType {
    associated,
    gotAddress,
    disconnected
  };

  struct Event {
    EventType type;
    int reason;
    char ssid[33];
  };

  static StationRadio radio;
  static wifiLogic::Join attempt(radio);
  static QueueHandle_t events = nullptr;
  static std::vector<wifiLogic::Network> found;
  static String savedName;
  static String savedSecret;
  static bool saveOnSuccess = false;
  static bool joinResult = false;
  static bool scanRequested = false;
  static bool scanStarted = false;
  static bool scanResult = false;
  static bool scanSucceeded = false;
  static uint32_t scanRequestedAt = 0;
  static uint32_t scanTriedAt = 0;

  // Runs on the network event task, so it only queues what happened.
  static void onEvent(arduino_event_id_t id, arduino_event_info_t info) {
    Event event = {};
    switch (id) {
      case ARDUINO_EVENT_WIFI_STA_CONNECTED:
        event.type = EventType::associated;
        memcpy(event.ssid, info.wifi_sta_connected.ssid, std::min<size_t>(info.wifi_sta_connected.ssid_len, 32));
        break;
      case ARDUINO_EVENT_WIFI_STA_GOT_IP:
        event.type = EventType::gotAddress;
        break;
      case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
        event.type = EventType::disconnected;
        event.reason = info.wifi_sta_disconnected.reason;
        break;
      default:
        return;
    }
    xQueueSend(events, &event, 0);
  }

  void begin() {
    events = xQueueCreate(16, sizeof(Event));
    // Keep the Wi-Fi driver from storing unverified passwords in flash.
    WiFi.persistent(false);
    WiFi.onEvent(onEvent);
    WiFi.mode(WIFI_STA);
    // Waits until the interface is up.
    WiFi.STA.begin();
    WiFi.STA.setAutoReconnect(false);
    if (!settings::loadCredentials(savedName, savedSecret)) {
      savedName = "";
      savedSecret = "";
    }
  }

  void startScan() {
    cancel();
    if (!connected()) {
      // A pending connection attempt makes a scan fail.
      radio.leave();
    }
    scanRequested = true;
    scanStarted = false;
    scanResult = false;
    scanRequestedAt = millis();
    scanTriedAt = scanRequestedAt - scanRetryMs;
  }

  bool scanning() {
    return scanRequested;
  }

  bool takeScanResult(bool &succeeded) {
    if (!scanResult) {
      return false;
    }
    scanResult = false;
    succeeded = scanSucceeded;
    return true;
  }

  const std::vector<wifiLogic::Network> &networks() {
    return found;
  }

  static wifiLogic::Security securityOf(wifi_auth_mode_t mode) {
    switch (mode) {
      case WIFI_AUTH_OPEN:
        return wifiLogic::Security::open;
      case WIFI_AUTH_WPA_PSK:
      case WIFI_AUTH_WPA2_PSK:
      case WIFI_AUTH_WPA_WPA2_PSK:
      case WIFI_AUTH_WPA3_PSK:
      case WIFI_AUTH_WPA2_WPA3_PSK:
        return wifiLogic::Security::password;
      default:
        return wifiLogic::Security::unsupported;
    }
  }

  static void finishScan(bool succeeded) {
    scanRequested = false;
    scanSucceeded = succeeded;
    scanResult = true;
    WiFi.scanDelete();
  }

  static void updateScan() {
    if (!scanRequested) {
      return;
    }
    uint32_t now = millis();
    if (now - scanRequestedAt >= scanTimeoutMs) {
      finishScan(false);
      return;
    }
    if (!scanStarted) {
      if (now - scanTriedAt >= scanRetryMs) {
        scanTriedAt = now;
        scanStarted = WiFi.scanNetworks(true) != WIFI_SCAN_FAILED;
      }
      return;
    }
    int count = WiFi.scanComplete();
    if (count == WIFI_SCAN_RUNNING) {
      return;
    }
    if (count < 0) {
      scanStarted = false;
      return;
    }
    std::vector<wifiLogic::Network> raw;
    for (int index = 0; index < count; index++) {
      wifiLogic::Network network;
      network.ssid = WiFi.SSID(index).c_str();
      network.rssi = WiFi.RSSI(index);
      network.security = securityOf(WiFi.encryptionType(index));
      raw.push_back(network);
    }
    found = wifiLogic::mergeNetworks(raw);
    finishScan(true);
  }

  void join(const String &ssid, const String &password, bool save) {
    if (scanRequested) {
      scanRequested = false;
      WiFi.scanDelete();
    }
    saveOnSuccess = save;
    joinResult = false;
    xQueueReset(events);
    attempt.start(ssid.c_str(), password.c_str(), millis());
  }

  void cancel() {
    attempt.cancel();
    joinResult = false;
  }

  void forget() {
    cancel();
    settings::forgetCredentials();
    savedName = "";
    savedSecret = "";
    radio.leave();
  }

  bool joining() {
    return attempt.active();
  }

  wifiLogic::Phase phase() {
    return attempt.phase();
  }

  wifiLogic::Failure failure() {
    return attempt.failure();
  }

  String joinSsid() {
    return attempt.ssid().c_str();
  }

  String joinPassword() {
    return attempt.password().c_str();
  }

  bool takeJoinResult() {
    bool result = joinResult;
    joinResult = false;
    return result;
  }

  bool connected() {
    return !attempt.active() && radio.linkUp() && static_cast<uint32_t>(WiFi.STA.localIP()) != 0;
  }

  String connectedSsid() {
    return connected() ? WiFi.STA.SSID() : String();
  }

  String address() {
    return connected() ? WiFi.STA.localIP().toString() : String();
  }

  int rssi() {
    return connected() ? WiFi.STA.RSSI() : 0;
  }

  String savedSsid() {
    return savedName;
  }

  String savedPassword() {
    return savedSecret;
  }

  void update() {
    bool wasActive = attempt.active();
    Event event;
    while (xQueueReceive(events, &event, 0) == pdTRUE) {
      switch (event.type) {
        case EventType::associated:
          attempt.onAssociated(event.ssid);
          break;
        case EventType::gotAddress:
          attempt.onGotAddress();
          break;
        case EventType::disconnected:
          if (attempt.active()) {
            Serial.printf("Wi-Fi disconnected while joining, reason %d\n", event.reason);
          }
          attempt.onDisconnected(event.reason);
          break;
      }
    }
    attempt.tick(millis());
    if (wasActive && !attempt.active()) {
      if (attempt.phase() == wifiLogic::Phase::connected) {
        WiFi.STA.setAutoReconnect(true);
        if (saveOnSuccess && settings::saveCredentials(joinSsid(), joinPassword())) {
          savedName = joinSsid();
          savedSecret = joinPassword();
        }
      }
      joinResult = true;
    }
    updateScan();
  }
}
