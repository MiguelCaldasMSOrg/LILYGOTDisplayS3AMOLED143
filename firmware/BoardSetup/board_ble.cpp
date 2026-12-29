#include "board_ble.h"

#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEServer.h>

namespace bluetooth {
  static constexpr uint32_t scanSeconds = 4;

  class ServerEvents: public BLEServerCallbacks {
    void onDisconnect(BLEServer *server) override {
      BLEDevice::startAdvertising();
    }
  };

  static ServerEvents serverEvents;
  static BLEServer *server = nullptr;
  static BLECharacteristic *batteryLevel = nullptr;
  static volatile bool scanRunning = false;
  static uint8_t level = 0;

  static void scanFinished(BLEScanResults results) {
    scanRunning = false;
  }

  bool start(const char *name) {
    if (server != nullptr) {
      return true;
    }
    BLEDevice::init(name);
    server = BLEDevice::createServer();
    if (server == nullptr) {
      BLEDevice::deinit(false);
      return false;
    }
    server->setCallbacks(&serverEvents);
    // Battery Service and Battery Level from the Bluetooth assigned numbers.
    BLEService *service = server->createService(BLEUUID(static_cast<uint16_t>(0x180f)));
    batteryLevel = service->createCharacteristic(BLEUUID(static_cast<uint16_t>(0x2a19)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
    batteryLevel->setValue(&level, 1);
    service->start();
    BLEAdvertising *advertising = BLEDevice::getAdvertising();
    advertising->addServiceUUID(service->getUUID());
    advertising->setScanResponse(true);
    BLEDevice::startAdvertising();
    return true;
  }

  void stop() {
    if (server == nullptr) {
      return;
    }
    scanRunning = false;
    BLEDevice::deinit(false);
    server = nullptr;
    batteryLevel = nullptr;
  }

  bool running() {
    return server != nullptr;
  }

  bool connected() {
    return server != nullptr && server->getConnectedCount() > 0;
  }

  void setBatteryLevel(uint8_t percent) {
    if (percent == level) {
      return;
    }
    level = percent;
    if (batteryLevel != nullptr) {
      batteryLevel->setValue(&level, 1);
      if (connected()) {
        batteryLevel->notify();
      }
    }
  }

  bool startScan(const char *name) {
    if (!start(name) || scanRunning) {
      return false;
    }
    BLEScan *scan = BLEDevice::getScan();
    scan->clearResults();
    scan->setActiveScan(true);
    scanRunning = scan->start(scanSeconds, scanFinished, false);
    return scanRunning;
  }

  bool scanning() {
    return scanRunning;
  }

  String scanSummary(int maximumLines) {
    if (server == nullptr || scanRunning) {
      return "";
    }
    BLEScanResults *results = BLEDevice::getScan()->getResults();
    String summary;
    int count = results->getCount();
    for (int index = 0; index < count && index < maximumLines; index++) {
      BLEAdvertisedDevice device = results->getDevice(index);
      String label = device.getName().length() > 0 ? device.getName() : device.getAddress().toString();
      summary += label.substring(0, 20) + "  " + String(device.getRSSI()) + "dBm\n";
    }
    if (count > maximumLines) {
      summary += "+" + String(count - maximumLines) + " more\n";
    }
    return summary;
  }
}
