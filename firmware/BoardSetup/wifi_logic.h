#pragma once

#include <stdint.h>
#include <string>
#include <vector>

// Network list handling and the join state machine. No hardware access, so they can be tested on a computer.
namespace wifiLogic {
  enum class Security {
    open,
    password,
    unsupported
  };

  struct Network {
    std::string ssid;
    int rssi = 0;
    Security security = Security::open;
  };

  // Drops unnamed networks, keeps the strongest entry of each name and sorts by signal strength.
  std::vector<Network> mergeNetworks(const std::vector<Network> &found);
  int signalBars(int rssi);
  bool isValidPassword(Security security, const std::string &password);

  // Radio operations the join state machine needs.
  class Radio {
    public:
      virtual ~Radio() = default;
      // True while the station is associated with any access point.
      virtual bool linkUp() = 0;
      virtual void leave() = 0;
      virtual bool join(const std::string &ssid, const std::string &password) = 0;
      virtual void retry() = 0;
      // True when the station is associated with this network and has an address.
      virtual bool connectedTo(const std::string &ssid) = 0;
  };

  enum class Phase {
    idle,
    leaving,
    authenticating,
    addressing,
    connected,
    failed
  };

  enum class Failure {
    none,
    notFound,
    wrongPassword,
    noAddress,
    timeout,
    rejected
  };

  // Verifies that the requested network, and not an earlier link, is the one that connected.
  class Join {
    public:
      static constexpr uint32_t timeoutMs = 20000;
      static constexpr uint32_t settleMs = 100;

      explicit Join(Radio &radio);
      void start(const std::string &ssid, const std::string &password, uint32_t now);
      void cancel();
      void onAssociated(const std::string &ssid);
      void onGotAddress();
      void onDisconnected(int reason);
      void tick(uint32_t now);
      bool active() const;
      Phase phase() const;
      Failure failure() const;
      const std::string &ssid() const;
      const std::string &password() const;

    private:
      void fail(Failure failure);

      Radio &radio;
      std::string targetSsid;
      std::string targetPassword;
      Phase currentPhase = Phase::idle;
      Failure lastFailure = Failure::none;
      uint32_t startedAt = 0;
      uint32_t clearSince = 0;
      uint32_t lastLeave = 0;
      bool clear = false;
      int authFailures = 0;
      int missingFailures = 0;
      int otherFailures = 0;
  };
}
