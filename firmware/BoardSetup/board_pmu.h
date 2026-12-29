#pragma once

#include <stdint.h>

// SY6970 Li-ion charger, power path and 5V boost.
namespace pmu {
  enum class Charge {
    notCharging,
    preCharge,
    fastCharge,
    done
  };

  struct Status {
    bool powerGood = false;
    bool usbPresent = false;
    bool otgEnabled = false;
    bool chargingEnabled = false;
    bool batterySwitchOff = false;
    Charge charge = Charge::notCharging;
    int usbMillivolts = 0;
    int systemMillivolts = 0;
    int batteryMillivolts = 0;
    int chargeMilliamps = 0;
    uint8_t faults = 0;
  };

  // batteryFitted false applies the protection LILYGO requires for running from 5V without a battery.
  bool begin(bool batteryFitted);
  bool present();
  bool read(Status &status);
  void setBatteryFitted(bool fitted);
  void setChargingAllowed(bool allowed);
  bool chargingAllowed();
  // The 5V boost is only enabled while no external power is connected.
  bool setOtg(bool enabled);
  // Disconnects the battery. Only possible without external power; plugging in power reconnects it.
  bool powerOff();
  // Call regularly to keep the battery-less protection applied.
  void update();
  const char *chargeName(Charge charge);
}
