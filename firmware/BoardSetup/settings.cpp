#include "settings.h"

#include <Preferences.h>

namespace settings {
  static const char *wifiSpace = "wifi-setup";
  static const char *boardSpace = "board";
  static const char *credentialsKey = "credentials";

  // One record, so that the name and password are always written together.
  struct Credentials {
    char ssid[33];
    char password[65];
  };

  bool loadCredentials(String &ssid, String &password) {
    Preferences preferences;
    Credentials stored = {};
    if (!preferences.begin(wifiSpace, true)) {
      return false;
    }
    bool found = preferences.getBytesLength(credentialsKey) == sizeof(stored) && preferences.getBytes(credentialsKey, &stored, sizeof(stored)) == sizeof(stored);
    preferences.end();
    if (!found || stored.ssid[0] == '\0') {
      return false;
    }
    stored.ssid[sizeof(stored.ssid) - 1] = '\0';
    stored.password[sizeof(stored.password) - 1] = '\0';
    ssid = stored.ssid;
    password = stored.password;
    return true;
  }

  bool saveCredentials(const String &ssid, const String &password) {
    Preferences preferences;
    Credentials stored = {};
    if (ssid.length() == 0 || ssid.length() >= sizeof(stored.ssid) || password.length() >= sizeof(stored.password) || !preferences.begin(wifiSpace, false)) {
      return false;
    }
    strlcpy(stored.ssid, ssid.c_str(), sizeof(stored.ssid));
    strlcpy(stored.password, password.c_str(), sizeof(stored.password));
    bool saved = preferences.putBytes(credentialsKey, &stored, sizeof(stored)) == sizeof(stored);
    preferences.end();
    return saved;
  }

  void forgetCredentials() {
    Preferences preferences;
    if (preferences.begin(wifiSpace, false)) {
      preferences.clear();
      preferences.end();
    }
  }

  bool batteryFitted() {
    Preferences preferences;
    preferences.begin(boardSpace, true);
    bool fitted = preferences.getBool("battery", true);
    preferences.end();
    return fitted;
  }

  void setBatteryFitted(bool fitted) {
    Preferences preferences;
    preferences.begin(boardSpace, false);
    preferences.putBool("battery", fitted);
    preferences.end();
  }

  uint8_t brightness() {
    Preferences preferences;
    preferences.begin(boardSpace, true);
    uint8_t level = preferences.getUChar("brightness", 200);
    preferences.end();
    return level;
  }

  void setBrightness(uint8_t level) {
    Preferences preferences;
    preferences.begin(boardSpace, false);
    preferences.putUChar("brightness", level);
    preferences.end();
  }

  int utcOffsetMinutes() {
    Preferences preferences;
    preferences.begin(boardSpace, true);
    int minutes = preferences.getInt("utc-offset", 0);
    preferences.end();
    return minutes;
  }

  void setUtcOffsetMinutes(int minutes) {
    Preferences preferences;
    preferences.begin(boardSpace, false);
    preferences.putInt("utc-offset", minutes);
    preferences.end();
  }
}
