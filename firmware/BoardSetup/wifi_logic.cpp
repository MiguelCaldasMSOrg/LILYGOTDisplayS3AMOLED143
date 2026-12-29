#include "wifi_logic.h"

#include <algorithm>

namespace wifiLogic {
  // Disconnect reason codes from esp_wifi_types.h.
  static constexpr int reasonAuthExpire = 2;
  static constexpr int reasonAssocLeave = 8;
  static constexpr int reasonMicFailure = 14;
  static constexpr int reasonHandshakeTimeout = 15;
  static constexpr int reasonNoApFound = 201;
  static constexpr int reasonAuthFail = 202;
  static constexpr int reasonHandshakeFailed = 204;

  std::vector<Network> mergeNetworks(const std::vector<Network> &found) {
    std::vector<Network> result;
    for (const Network &candidate: found) {
      if (candidate.ssid.empty()) {
        continue;
      }
      auto existing = std::find_if(result.begin(), result.end(), [&candidate](const Network &entry) {
        return entry.ssid == candidate.ssid;
      });
      if (existing == result.end()) {
        result.push_back(candidate);
      } else if (candidate.rssi > existing->rssi) {
        *existing = candidate;
      }
    }
    std::stable_sort(result.begin(), result.end(), [](const Network &left, const Network &right) {
      return left.rssi > right.rssi;
    });
    return result;
  }

  int signalBars(int rssi) {
    if (rssi >= -55) {
      return 4;
    }
    if (rssi >= -67) {
      return 3;
    }
    if (rssi >= -78) {
      return 2;
    }
    return 1;
  }

  bool isValidPassword(Security security, const std::string &password) {
    if (security == Security::open) {
      return password.empty();
    }
    if (security != Security::password || password.size() < 8 || password.size() > 63) {
      return false;
    }
    return std::all_of(password.begin(), password.end(), [](char character) {
      return character >= ' ' && character <= '~';
    });
  }

  Join::Join(Radio &radio): radio(radio) {
  }

  void Join::start(const std::string &ssid, const std::string &password, uint32_t now) {
    targetSsid = ssid;
    targetPassword = password;
    currentPhase = Phase::leaving;
    lastFailure = Failure::none;
    startedAt = now;
    lastLeave = now;
    clear = false;
    authFailures = 0;
    missingFailures = 0;
    otherFailures = 0;
    radio.leave();
  }

  void Join::cancel() {
    if (active()) {
      radio.leave();
    }
    currentPhase = Phase::idle;
  }

  void Join::onAssociated(const std::string &ssid) {
    if (currentPhase == Phase::authenticating && ssid == targetSsid) {
      currentPhase = Phase::addressing;
    }
  }

  void Join::onGotAddress() {
    if (currentPhase == Phase::addressing && radio.connectedTo(targetSsid)) {
      currentPhase = Phase::connected;
    }
  }

  void Join::onDisconnected(int reason) {
    // Events that arrive while leaving belong to the earlier link.
    if ((currentPhase != Phase::authenticating && currentPhase != Phase::addressing) || reason == reasonAssocLeave) {
      return;
    }
    if (reason == reasonAuthExpire || reason == reasonMicFailure || reason == reasonHandshakeTimeout || reason == reasonAuthFail || reason == reasonHandshakeFailed) {
      authFailures++;
      if (authFailures >= 2) {
        fail(Failure::wrongPassword);
        return;
      }
    } else if (reason == reasonNoApFound) {
      missingFailures++;
      if (missingFailures >= 2) {
        fail(Failure::notFound);
        return;
      }
    } else {
      otherFailures++;
      if (otherFailures >= 4) {
        fail(Failure::rejected);
        return;
      }
    }
    currentPhase = Phase::authenticating;
    radio.retry();
  }

  void Join::tick(uint32_t now) {
    if (!active()) {
      return;
    }
    if (now - startedAt >= timeoutMs) {
      fail(currentPhase == Phase::addressing ? Failure::noAddress : Failure::timeout);
      return;
    }
    if (currentPhase == Phase::addressing && radio.connectedTo(targetSsid)) {
      currentPhase = Phase::connected;
      return;
    }
    if (currentPhase != Phase::leaving) {
      return;
    }
    if (radio.linkUp()) {
      clear = false;
      if (now - lastLeave >= 500) {
        lastLeave = now;
        radio.leave();
      }
    } else if (!clear) {
      clear = true;
      clearSince = now;
    } else if (now - clearSince >= settleMs) {
      if (radio.join(targetSsid, targetPassword)) {
        currentPhase = Phase::authenticating;
      } else {
        clear = false;
      }
    }
  }

  bool Join::active() const {
    return currentPhase == Phase::leaving || currentPhase == Phase::authenticating || currentPhase == Phase::addressing;
  }

  Phase Join::phase() const {
    return currentPhase;
  }

  Failure Join::failure() const {
    return lastFailure;
  }

  const std::string &Join::ssid() const {
    return targetSsid;
  }

  const std::string &Join::password() const {
    return targetPassword;
  }

  void Join::fail(Failure failure) {
    currentPhase = Phase::failed;
    lastFailure = failure;
    radio.leave();
  }
}
