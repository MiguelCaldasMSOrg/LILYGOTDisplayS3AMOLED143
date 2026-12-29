#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <Preferences.h>
#include <SD.h>
#include <SPI.h>
#include <WiFi.h>
#include <Wire.h>

#ifndef DISPLAY_CO5300
#define DISPLAY_CO5300 0
#endif

constexpr int displayEnable = 16;
constexpr int touchAddress = 0x38;
constexpr int rtcAddress = 0x51;
constexpr int powerAddress = 0x6a;
constexpr int batteryPin = 4;
constexpr int sdChipSelect = 38;
constexpr uint32_t connectionTimeout = 20000;
constexpr int rowsPerPage = 4;

Arduino_ESP32QSPI displayBus(10, 12, 11, 13, 14, 15);
#if DISPLAY_CO5300
Arduino_CO5300 display(&displayBus, 17, 0, 466, 466, 6, 0, 0, 0);
#else
Arduino_SH8601 display(&displayBus, 17, 0, 466, 466);
#endif
SPIClass sdBus(HSPI);
Preferences preferences;

enum class Screen { scanning, networks, password, connecting, connected };
Screen screen = Screen::scanning;
String selectedSsid;
String password;
String message;
int networkCount = 0;
int networkOffset = 0;
int keyboardPage = 0;
bool touched = false;
bool saveOnConnect = false;
bool storageReady = false;
bool displayReady = false;
uint32_t connectionStarted = 0;

struct Credentials {
  char ssid[33];
  char password[64];
};

const char *keyPages[] = {
  "qwertyuiopasdfghjkl zxcvbnm",
  "QWERTYUIOPASDFGHJKL ZXCVBNM",
  "1234567890-/:;()$&@\".,?!'[]{}",
  "#%^*+=_\\|~<>`"
};
constexpr int keyPageCount = sizeof(keyPages) / sizeof(keyPages[0]);

void text(int x, int y, const String &value, uint16_t color = 0xffff, int size = 2) {
  display.setTextColor(color);
  display.setTextSize(size);
  display.setCursor(x, y);
  display.print(value);
}

void button(int x, int y, int w, int h, const String &label, uint16_t color = 0x29c7) {
  display.fillRoundRect(x, y, w, h, 10, color);
  text(x + 10, y + (h - 16) / 2, label);
}

void draw() {
  display.fillScreen(0x0861);
  text(125, 64, "WI-FI SETUP", 0x7dff, 3);
  if (screen == Screen::scanning) {
    text(120, 210, "Scanning...");
  } else if (screen == Screen::networks) {
    text(92, 110, "Choose a network", 0xbdf7);
    if (networkCount == 0) {
      text(104, 190, "No networks found");
    }
    for (int i = 0; i < rowsPerPage && networkOffset + i < networkCount; i++) {
      int index = networkOffset + i;
      String name = WiFi.SSID(index);
      if (name.length() > 19) {
        name = name.substring(0, 18) + "~";
      }
      button(75, 142 + i * 48, 316, 42, name);
      text(339, 155 + i * 48, WiFi.encryptionType(index) == WIFI_AUTH_OPEN ? "O" : "*", 0x7dff);
    }
    button(70, 350, 105, 42, "Scan");
    button(185, 350, 95, 42, "Prev");
    button(290, 350, 105, 42, "Next");
  } else if (screen == Screen::password) {
    String name = selectedSsid;
    if (name.length() > 23) {
      name = name.substring(0, 22) + "~";
    }
    text(82, 110, name, 0xbdf7);
    text(90, 139, "Password: " + String(password.length()) + " chars");
    const char *keys = keyPages[keyboardPage];
    int keyCount = strlen(keys);
    for (int i = 0; i < keyCount; i++) {
      int x = 53 + (i % 10) * 36;
      int y = 175 + (i / 10) * 49;
      display.fillRoundRect(x, y, 33, 43, 5, 0x29c7);
      text(x + 10, y + 13, keys[i] == ' ' ? "_" : String(keys[i]));
    }
    button(57, 338, 83, 42, "Page");
    button(147, 338, 70, 42, "Del");
    button(224, 338, 83, 42, "Back");
    button(314, 338, 94, 42, "Join", 0x05a9);
  } else if (screen == Screen::connecting) {
    text(128, 200, "Connecting...");
    text(90, 235, selectedSsid.substring(0, 23), 0xbdf7);
  } else {
    text(147, 180, "Connected", 0x07e0, 3);
    text(90, 225, selectedSsid.substring(0, 23));
    text(105, 255, WiFi.localIP().toString(), 0xbdf7);
    button(150, 320, 166, 46, "Networks");
  }
  if (message.length() > 0) {
    text(95, 408, message.substring(0, 23), 0xfda0);
  }
}

bool probe(uint8_t address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

void scanNetworks() {
  WiFi.scanDelete();
  networkOffset = 0;
  networkCount = 0;
  screen = Screen::scanning;
  draw();
  int result = WiFi.scanNetworks(true);
  if (result == WIFI_SCAN_FAILED) {
    screen = Screen::networks;
    message = "Scan failed";
    draw();
  }
}

void connectNetwork(bool save) {
  WiFi.disconnect(false, false);
  WiFi.begin(selectedSsid.c_str(), password.c_str());
  saveOnConnect = save;
  connectionStarted = millis();
  screen = Screen::connecting;
  message = "";
  draw();
}

bool readTouch(int &x, int &y) {
  Wire.beginTransmission(touchAddress);
  Wire.write(0x02);
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom(touchAddress, 5) != 5) {
    return false;
  }
  uint8_t count = Wire.read() & 0x0f;
  uint8_t xHigh = Wire.read();
  uint8_t xLow = Wire.read();
  uint8_t yHigh = Wire.read();
  uint8_t yLow = Wire.read();
  x = ((xHigh & 0x0f) << 8) | xLow;
  y = ((yHigh & 0x0f) << 8) | yLow;
  return count > 0 && x < 466 && y < 466;
}

void handleTouch(int x, int y) {
  if (screen == Screen::networks) {
    if (x >= 75 && x < 391 && y >= 142 && y < 334) {
      int row = (y - 142) / 48;
      int index = networkOffset + row;
      if (index < networkCount && (y - 142) % 48 < 42) {
        selectedSsid = WiFi.SSID(index);
        password = "";
        message = "";
        if (WiFi.encryptionType(index) == WIFI_AUTH_OPEN) {
          connectNetwork(true);
        } else {
          keyboardPage = 0;
          screen = Screen::password;
          draw();
        }
      }
    } else if (y >= 350 && y < 392) {
      if (x >= 70 && x < 175) {
        message = "";
        scanNetworks();
      } else if (x >= 185 && x < 280) {
        networkOffset = max(0, networkOffset - rowsPerPage);
        draw();
      } else if (x >= 290 && x < 395) {
        if (networkOffset + rowsPerPage < networkCount) {
          networkOffset += rowsPerPage;
        }
        draw();
      }
    }
  } else if (screen == Screen::password) {
    if (x >= 53 && x < 413 && y >= 175 && y < 322) {
      int column = (x - 53) / 36;
      int row = (y - 175) / 49;
      int index = row * 10 + column;
      if ((x - 53) % 36 < 33 && (y - 175) % 49 < 43 && index < static_cast<int>(strlen(keyPages[keyboardPage])) && password.length() < 63) {
        password += keyPages[keyboardPage][index];
        draw();
      }
    } else if (y >= 338 && y < 380) {
      if (x >= 57 && x < 140) {
        keyboardPage = (keyboardPage + 1) % keyPageCount;
      } else if (x >= 147 && x < 217 && password.length() > 0) {
        password.remove(password.length() - 1);
      } else if (x >= 224 && x < 307) {
        password = "";
        screen = Screen::networks;
      } else if (x >= 314 && x < 408) {
        if (password.length() < 8) {
          message = "Minimum 8 chars";
        } else {
          connectNetwork(true);
          return;
        }
      }
      draw();
    }
  } else if (screen == Screen::connected && x >= 150 && x < 316 && y >= 320 && y < 366) {
    message = "";
    scanNetworks();
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(displayEnable, OUTPUT);
  digitalWrite(displayEnable, HIGH);
  Wire.begin(7, 6);
  analogReadResolution(12);
  analogSetPinAttenuation(batteryPin, ADC_ATTENDB_MAX);
  Serial.printf("Touch: %s, RTC: %s, PMU: %s\n", probe(touchAddress) ? "present" : "missing", probe(rtcAddress) ? "present" : "missing", probe(powerAddress) ? "present" : "missing");
  Serial.printf("Battery ADC estimate: %u mV\n", analogReadMilliVolts(batteryPin) * 2);
  sdBus.begin(41, 40, 39, sdChipSelect);
  Serial.printf("microSD: %s\n", SD.begin(sdChipSelect, sdBus) ? "mounted" : "not mounted");
  if (!display.begin(80000000)) {
    Serial.println("Display initialization failed");
    return;
  }
  displayReady = true;
  display.setBrightness(180);
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  storageReady = preferences.begin("wifi-setup", false);
  if (!storageReady) {
    Serial.println("Wi-Fi credential storage unavailable");
  }
  Credentials saved = {};
  if (storageReady && preferences.getBytesLength("credentials") == sizeof(saved) && preferences.getBytes("credentials", &saved, sizeof(saved)) == sizeof(saved) && saved.ssid[0] != '\0' && saved.ssid[32] == '\0' && saved.password[63] == '\0') {
    selectedSsid = saved.ssid;
    password = saved.password;
    connectNetwork(false);
  } else {
    scanNetworks();
  }
}

void loop() {
  if (!displayReady) {
    delay(1000);
    return;
  }
  if (screen == Screen::scanning) {
    int result = WiFi.scanComplete();
    if (result >= 0) {
      networkCount = result;
      screen = Screen::networks;
      draw();
    } else if (result == WIFI_SCAN_FAILED) {
      message = "Scan failed";
      screen = Screen::networks;
      draw();
    }
  } else if (screen == Screen::connecting) {
    if (WiFi.status() == WL_CONNECTED) {
      if (saveOnConnect) {
        Credentials saved = {};
        selectedSsid.toCharArray(saved.ssid, sizeof(saved.ssid));
        password.toCharArray(saved.password, sizeof(saved.password));
        if (!storageReady || preferences.putBytes("credentials", &saved, sizeof(saved)) != sizeof(saved)) {
          message = "Could not save Wi-Fi";
          Serial.println("Failed to save Wi-Fi credentials");
        }
      }
      password = "";
      screen = Screen::connected;
      draw();
    } else if (millis() - connectionStarted >= connectionTimeout) {
      WiFi.disconnect(false, false);
      password = "";
      message = "Connection failed";
      scanNetworks();
    }
  } else if (screen == Screen::connected && WiFi.status() != WL_CONNECTED) {
    message = "Connection lost";
    scanNetworks();
  }
  int x = 0;
  int y = 0;
  bool down = readTouch(x, y);
  if (down && !touched) {
    handleTouch(x, y);
  }
  touched = down;
  delay(30);
}
