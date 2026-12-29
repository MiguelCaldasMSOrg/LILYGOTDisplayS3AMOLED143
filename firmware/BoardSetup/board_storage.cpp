#include "board_storage.h"

#include <FFat.h>
#include <SD.h>
#include <SPI.h>

#include "board_config.h"

namespace storage {
  static SPIClass sdBus(HSPI);
  static bool sdMounted = false;
  static bool flashMounted = false;

  static bool roundTrip(fs::FS &volume) {
    const char *path = "/board-test.txt";
    const String expected = "board test";
    File file = volume.open(path, FILE_WRITE);
    if (!file) {
      return false;
    }
    bool written = file.print(expected) == expected.length();
    file.close();
    file = volume.open(path, FILE_READ);
    bool matches = file && file.readString() == expected;
    file.close();
    volume.remove(path);
    return written && matches;
  }

  bool mountSd() {
    unmountSd();
    sdBus.begin(pins::sdClock, pins::sdMiso, pins::sdMosi, pins::sdCs);
    sdMounted = SD.begin(pins::sdCs, sdBus, 20000000);
    return sdMounted;
  }

  void unmountSd() {
    if (sdMounted) {
      SD.end();
      sdMounted = false;
    }
  }

  Volume sdInfo() {
    Volume info;
    info.mounted = sdMounted;
    if (sdMounted) {
      info.totalBytes = SD.totalBytes();
      info.usedBytes = SD.usedBytes();
    }
    return info;
  }

  bool mountFlash() {
    if (!flashMounted) {
      flashMounted = FFat.begin(false);
    }
    return flashMounted;
  }

  bool formatFlash() {
    if (flashMounted) {
      FFat.end();
      flashMounted = false;
    }
    return FFat.format() && mountFlash();
  }

  Volume flashInfo() {
    Volume info;
    info.mounted = flashMounted;
    if (flashMounted) {
      info.totalBytes = FFat.totalBytes();
      info.usedBytes = FFat.usedBytes();
    }
    return info;
  }

  bool testSd() {
    return sdMounted && roundTrip(SD);
  }

  bool testFlash() {
    return mountFlash() && roundTrip(FFat);
  }

  bool listSd(Print &out) {
    if (!sdMounted) {
      out.println("microSD is not mounted");
      return false;
    }
    File root = SD.open("/");
    for (File entry = root.openNextFile(); entry; entry = root.openNextFile()) {
      out.printf("%s%s %llu\n", entry.name(), entry.isDirectory() ? "/" : "", static_cast<unsigned long long>(entry.size()));
    }
    return true;
  }
}
