#pragma once

#include <Arduino.h>

// microSD card on its own SPI bus, and the FAT partition in flash.
namespace storage {
  struct Volume {
    bool mounted = false;
    uint64_t totalBytes = 0;
    uint64_t usedBytes = 0;
  };

  bool mountSd();
  void unmountSd();
  Volume sdInfo();
  // Mounts the FAT partition without formatting it.
  bool mountFlash();
  // Erases every file in the FAT partition.
  bool formatFlash();
  Volume flashInfo();
  // Writes, reads back and deletes a small file.
  bool testSd();
  bool testFlash();
  void listSd(Print &out);
}
