#pragma once

#include <string>
#include <vector>

#include "wifi_logic.h"

// Touch screens for the round 466x466 panel. Depends only on LVGL, so it can be rendered on a computer.
namespace ui {
  class Handler {
    public:
      virtual ~Handler() = default;
      virtual void onScan() = 0;
      virtual void onSelectNetwork(size_t index) = 0;
      virtual void onJoin(const std::string &password) = 0;
      virtual void onCancel() = 0;
      virtual void onRetry() = 0;
      virtual void onForget() = 0;
      virtual void onNetworks() = 0;
      virtual void onDevice() = 0;
      virtual void onMenu(int item) = 0;
      virtual void onPageButton(int button) = 0;
      virtual void onBack() = 0;
  };

  struct Page {
    std::string title;
    std::string body;
    // Up to four actions in two rows; empty labels leave the place free.
    std::vector<std::string> buttons;
  };

  void begin(Handler &handler);
  void showScanning();
  void showNetworks(const std::vector<wifiLogic::Network> &networks, const std::string &connectedSsid, const std::string &savedSsid, const std::string &message);
  void showPassword(const std::string &ssid, const std::string &password);
  void showJoining(const std::string &ssid, const std::string &step);
  void setJoiningStep(const std::string &step);
  void showConnected(const std::string &ssid, const std::string &address, int rssi);
  void setConnectionDetail(const std::string &address, int rssi);
  void showFailure(const std::string &ssid, const std::string &reason, const std::string &hint);
  void showMenu(const std::vector<std::string> &items);
  void showPage(const Page &page);
  // Replaces the text and button labels of the page on screen.
  void updatePage(const Page &page);
  // Puts a dot on the page on screen and leaves it there until the next call.
  void markTouch(int x, int y);
  // Short notice over the current screen.
  void showNotice(const std::string &text);
}
